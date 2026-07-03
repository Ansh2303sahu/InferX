#include "inferx/model/model_loader.hpp"

#include "inferx/operators/operator_type.hpp"
#include "inferx/security/crypto.hpp"

#include <charconv>
#include <fstream>
#include <sstream>
#include <unordered_map>

namespace inferx {

namespace {

Result<std::size_t> parse_size(std::string_view token) {
    std::size_t value = 0;
    const char *begin = token.data();
    const char *end = token.data() + token.size();
    auto [pointer, error] = std::from_chars(begin, end, value);
    if (error != std::errc{} || pointer != end) {
        return fail(ErrorCode::parse_error, "invalid non-negative integer: " + std::string(token));
    }
    return value;
}

Result<float> parse_float(std::string_view token) {
    float value = 0.0F;
    const char *begin = token.data();
    const char *end = token.data() + token.size();
    auto [pointer, error] = std::from_chars(begin, end, value);
    if (error != std::errc{} || pointer != end) {
        return fail(ErrorCode::parse_error, "invalid float value: " + std::string(token));
    }
    return value;
}

std::vector<std::string> split_tokens(const std::string &line) {
    std::istringstream stream(line);
    std::vector<std::string> tokens;
    for (std::string token; stream >> token;)
        tokens.push_back(std::move(token));
    return tokens;
}

} // namespace

Result<std::shared_ptr<Model>> ModelLoader::load(const std::filesystem::path &path) const {
    std::error_code file_error;
    const auto file_size = std::filesystem::file_size(path, file_error);
    if (file_error)
        return fail(ErrorCode::invalid_argument, "unable to inspect model file");
    if (file_size > limits_.max_model_bytes) {
        return fail(ErrorCode::resource_limit, "model file exceeds configured byte limit");
    }

    std::ifstream input(path);
    if (!input)
        return fail(ErrorCode::invalid_argument, "unable to open model file");

    auto graph = std::make_shared<Graph>(limits_);
    std::unordered_map<std::string, NodeId> nodes;
    std::vector<NodeId> outputs;
    std::string model_name;
    std::string model_version;
    bool header_seen = false;
    std::size_t line_number = 0;
    std::size_t constant_count = 0;

    for (std::string line; std::getline(input, line);) {
        ++line_number;
        if (line.size() > limits_.max_line_length) {
            return fail(ErrorCode::resource_limit, "model line exceeds configured length limit");
        }
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos || line[first] == '#')
            continue;
        auto tokens = split_tokens(line);
        if (tokens.empty())
            continue;

        auto parse_failure = [&](std::string message) -> std::unexpected<Error> {
            return fail(ErrorCode::parse_error,
                        "line " + std::to_string(line_number) + ": " + std::move(message));
        };

        if (!header_seen) {
            if (tokens.size() != 2 || tokens[0] != "INFERX_MODEL" || tokens[1] != "1") {
                return parse_failure("expected 'INFERX_MODEL 1' header");
            }
            header_seen = true;
            continue;
        }

        if (tokens[0] == "name") {
            if (tokens.size() != 2 || !model_name.empty())
                return parse_failure("invalid or duplicate model name");
            model_name = tokens[1];
        } else if (tokens[0] == "version") {
            if (tokens.size() != 2 || !model_version.empty())
                return parse_failure("invalid or duplicate model version");
            model_version = tokens[1];
        } else if (tokens[0] == "input") {
            if (tokens.size() < 4)
                return parse_failure("input syntax: input <name> <rank> <dims...>");
            auto rank = parse_size(tokens[2]);
            if (!rank)
                return parse_failure(rank.error().message);
            if (tokens.size() != 3 + *rank)
                return parse_failure("input rank does not match dimension count");
            std::vector<std::size_t> dimensions;
            dimensions.reserve(*rank);
            for (std::size_t i = 0; i < *rank; ++i) {
                auto dimension = parse_size(tokens[3 + i]);
                if (!dimension)
                    return parse_failure(dimension.error().message);
                dimensions.push_back(*dimension);
            }
            auto shape = Shape::create(std::move(dimensions), limits_);
            if (!shape)
                return parse_failure(shape.error().message);
            auto id = graph->add_input(tokens[1], *shape);
            if (!id)
                return parse_failure(id.error().message);
            nodes[tokens[1]] = *id;
        } else if (tokens[0] == "constant") {
            if (++constant_count > limits_.max_constants)
                return parse_failure("constant count exceeds configured limit");
            if (tokens.size() < 5)
                return parse_failure("constant syntax: constant <name> <rank> <dims...> <values...>");
            auto rank = parse_size(tokens[2]);
            if (!rank)
                return parse_failure(rank.error().message);
            if (tokens.size() < 3 + *rank)
                return parse_failure("constant dimensions are incomplete");
            std::vector<std::size_t> dimensions;
            dimensions.reserve(*rank);
            for (std::size_t i = 0; i < *rank; ++i) {
                auto dimension = parse_size(tokens[3 + i]);
                if (!dimension)
                    return parse_failure(dimension.error().message);
                dimensions.push_back(*dimension);
            }
            auto shape = Shape::create(std::move(dimensions), limits_);
            if (!shape)
                return parse_failure(shape.error().message);
            const std::size_t values_offset = 3 + *rank;
            if (tokens.size() - values_offset != shape->element_count()) {
                return parse_failure("constant value count does not match shape");
            }
            std::vector<float> values;
            values.reserve(shape->element_count());
            for (std::size_t i = values_offset; i < tokens.size(); ++i) {
                auto value = parse_float(tokens[i]);
                if (!value)
                    return parse_failure(value.error().message);
                values.push_back(*value);
            }
            auto tensor = Tensor::from_values<float>(*shape, values, limits_);
            if (!tensor)
                return parse_failure(tensor.error().message);
            auto id = graph->add_constant(tokens[1], std::move(*tensor));
            if (!id)
                return parse_failure(id.error().message);
            nodes[tokens[1]] = *id;
        } else if (tokens[0] == "op") {
            if (tokens.size() < 4)
                return parse_failure("op syntax: op <type> <name> <input...>");
            auto operation = parse_operator_type(tokens[1]);
            if (!operation)
                return parse_failure(operation.error().message);
            std::vector<NodeId> inputs;
            for (std::size_t i = 3; i < tokens.size(); ++i) {
                const auto iterator = nodes.find(tokens[i]);
                if (iterator == nodes.end())
                    return parse_failure("unknown operator input: " + tokens[i]);
                inputs.push_back(iterator->second);
            }
            auto id = graph->add_operation(tokens[2], *operation, std::move(inputs));
            if (!id)
                return parse_failure(id.error().message);
            nodes[tokens[2]] = *id;
        } else if (tokens[0] == "output") {
            if (tokens.size() != 2)
                return parse_failure("output syntax: output <node-name>");
            const auto iterator = nodes.find(tokens[1]);
            if (iterator == nodes.end())
                return parse_failure("unknown output node: " + tokens[1]);
            outputs.push_back(iterator->second);
        } else {
            return parse_failure("unknown directive: " + tokens[0]);
        }
    }

    if (!header_seen)
        return fail(ErrorCode::parse_error, "model header is missing");
    if (model_name.empty() || model_version.empty()) {
        return fail(ErrorCode::parse_error, "model name and version are required");
    }
    if (auto status = graph->set_outputs(std::move(outputs)); !status)
        return std::unexpected(status.error());
    if (auto status = graph->validate(); !status)
        return std::unexpected(status.error());

    auto digest = security::sha256_file(path.string(), limits_.max_model_bytes);
    if (!digest)
        return std::unexpected(digest.error());

    auto model = std::make_shared<Model>();
    model->name = std::move(model_name);
    model->version = std::move(model_version);
    model->graph = std::move(graph);
    model->source_digest = std::move(*digest);
    return model;
}

} // namespace inferx
