#include "inferx/graph/graph.hpp"

#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace inferx {

Result<NodeId> Graph::insert_node(Node node) {
    if (nodes_.size() >= limits_.max_nodes) {
        return fail(ErrorCode::resource_limit, "graph node count exceeds configured limit");
    }
    if (node.name.empty()) {
        return fail(ErrorCode::invalid_argument, "node name cannot be empty");
    }
    if (name_index_.contains(node.name)) {
        return fail(ErrorCode::invalid_argument, "duplicate node name: " + node.name);
    }

    node.id = next_id_++;
    id_index_[node.id] = nodes_.size();
    name_index_[node.name] = node.id;
    nodes_.push_back(std::move(node));
    return nodes_.back().id;
}

Result<NodeId> Graph::add_input(std::string name, std::optional<Shape> declared_shape) {
    Node node;
    node.name = std::move(name);
    node.kind = NodeKind::input;
    node.declared_shape = std::move(declared_shape);
    return insert_node(std::move(node));
}

Result<NodeId> Graph::add_constant(std::string name, Tensor tensor) {
    Node node;
    node.name = std::move(name);
    node.kind = NodeKind::constant;
    node.constant = std::move(tensor);
    return insert_node(std::move(node));
}

Result<NodeId> Graph::add_operation(std::string name, OperatorType operation, std::vector<NodeId> inputs) {
    if (inputs.empty()) {
        return fail(ErrorCode::invalid_argument, "operation node requires at least one input");
    }
    for (NodeId input : inputs) {
        if (!id_index_.contains(input)) {
            return fail(ErrorCode::invalid_argument, "operation references an unknown input node");
        }
    }

    Node node;
    node.name = std::move(name);
    node.kind = NodeKind::operation;
    node.operation = operation;
    node.inputs = std::move(inputs);
    return insert_node(std::move(node));
}

Status Graph::set_outputs(std::vector<NodeId> outputs) {
    if (outputs.empty()) {
        return fail(ErrorCode::invalid_argument, "graph requires at least one output");
    }
    for (NodeId output : outputs) {
        if (!id_index_.contains(output)) {
            return fail(ErrorCode::invalid_argument, "graph output references an unknown node");
        }
    }
    outputs_ = std::move(outputs);
    return {};
}

const Node *Graph::find(NodeId id) const noexcept {
    const auto iterator = id_index_.find(id);
    if (iterator == id_index_.end())
        return nullptr;
    return &nodes_[iterator->second];
}

const Node *Graph::find(std::string_view name) const noexcept {
    const auto iterator = name_index_.find(std::string(name));
    if (iterator == name_index_.end())
        return nullptr;
    return find(iterator->second);
}

std::size_t Graph::input_count() const noexcept {
    return static_cast<std::size_t>(std::count_if(
        nodes_.begin(), nodes_.end(), [](const Node &node) { return node.kind == NodeKind::input; }));
}

Result<std::vector<NodeId>> Graph::topological_order() const {
    std::unordered_map<NodeId, std::size_t> indegree;
    std::unordered_map<NodeId, std::vector<NodeId>> adjacency;
    for (const auto &node : nodes_) {
        indegree[node.id] = node.inputs.size();
        for (NodeId input : node.inputs) {
            adjacency[input].push_back(node.id);
        }
    }

    std::queue<NodeId> ready;
    for (const auto &node : nodes_) {
        if (indegree[node.id] == 0)
            ready.push(node.id);
    }

    std::vector<NodeId> order;
    order.reserve(nodes_.size());
    while (!ready.empty()) {
        const NodeId current = ready.front();
        ready.pop();
        order.push_back(current);
        for (NodeId dependent : adjacency[current]) {
            auto &count = indegree[dependent];
            if (--count == 0)
                ready.push(dependent);
        }
    }

    if (order.size() != nodes_.size()) {
        return fail(ErrorCode::invalid_argument, "graph contains a cycle");
    }
    return order;
}

Status Graph::validate() const {
    if (nodes_.empty())
        return fail(ErrorCode::invalid_argument, "graph is empty");
    if (outputs_.empty())
        return fail(ErrorCode::invalid_argument, "graph outputs are not configured");

    for (const auto &node : nodes_) {
        if (node.kind == NodeKind::constant && !node.constant.has_value()) {
            return fail(ErrorCode::internal_error, "constant node has no tensor");
        }
        if (node.kind == NodeKind::operation) {
            const std::size_t expected =
                (node.operation == OperatorType::add || node.operation == OperatorType::matmul) ? 2U : 1U;
            if (node.inputs.size() != expected) {
                return fail(ErrorCode::invalid_argument, "operator '" +
                                                             std::string(to_string(node.operation)) +
                                                             "' has incorrect input count");
            }
        }
    }

    auto order = topological_order();
    if (!order)
        return std::unexpected(order.error());
    return {};
}

} // namespace inferx
