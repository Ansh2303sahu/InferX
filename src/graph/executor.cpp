#include "inferx/graph/executor.hpp"

#include "inferx/operators/kernels.hpp"

#include <unordered_map>

namespace inferx {

Result<TensorMap> GraphExecutor::execute(const Graph &graph, const TensorMap &inputs) const {
    if (auto status = graph.validate(); !status)
        return std::unexpected(status.error());
    auto order = graph.topological_order();
    if (!order)
        return std::unexpected(order.error());

    std::unordered_map<NodeId, Tensor> values;
    values.reserve(graph.nodes().size());

    for (NodeId id : *order) {
        const Node *node = graph.find(id);
        if (node == nullptr) {
            return fail(ErrorCode::internal_error, "execution plan references missing node");
        }

        if (node->kind == NodeKind::input) {
            const auto input = inputs.find(node->name);
            if (input == inputs.end()) {
                return fail(ErrorCode::invalid_argument, "missing required input tensor: " + node->name);
            }
            if (node->declared_shape.has_value() && input->second.shape() != *node->declared_shape) {
                return fail(ErrorCode::invalid_shape,
                            "input '" + node->name + "' expected shape " + node->declared_shape->to_string() +
                                " but received " + input->second.shape().to_string());
            }
            values.emplace(id, input->second);
            continue;
        }

        if (node->kind == NodeKind::constant) {
            values.emplace(id, *node->constant);
            continue;
        }

        std::vector<const Tensor *> operands;
        operands.reserve(node->inputs.size());
        for (NodeId input_id : node->inputs) {
            const auto value = values.find(input_id);
            if (value == values.end()) {
                return fail(ErrorCode::internal_error, "operator input was not materialised");
            }
            operands.push_back(&value->second);
        }

        Result<Tensor> result = fail(ErrorCode::unsupported_operator, "unreachable operator dispatch");
        switch (node->operation) {
        case OperatorType::add:
            result = ops::add(*operands[0], *operands[1], graph.limits());
            break;
        case OperatorType::relu:
            result = ops::relu(*operands[0], graph.limits());
            break;
        case OperatorType::softmax:
            result = ops::softmax(*operands[0], graph.limits());
            break;
        case OperatorType::matmul:
            result = ops::matmul(*operands[0], *operands[1], graph.limits());
            break;
        }
        if (!result) {
            auto error = result.error();
            error.message = "node '" + node->name + "': " + error.message;
            return std::unexpected(std::move(error));
        }
        values.emplace(id, std::move(*result));
    }

    TensorMap outputs;
    for (NodeId output_id : graph.outputs()) {
        const Node *node = graph.find(output_id);
        const auto value = values.find(output_id);
        if (node == nullptr || value == values.end()) {
            return fail(ErrorCode::internal_error, "graph output was not materialised");
        }
        outputs.emplace(node->name, value->second);
    }
    return outputs;
}

} // namespace inferx
