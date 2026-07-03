#pragma once

#include "inferx/core/error.hpp"
#include "inferx/core/resource_limits.hpp"
#include "inferx/operators/operator_type.hpp"
#include "inferx/tensor/shape.hpp"
#include "inferx/tensor/tensor.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace inferx {

using NodeId = std::uint64_t;

enum class NodeKind : std::uint8_t { input, constant, operation };

struct Node {
    NodeId id{};
    std::string name;
    NodeKind kind{NodeKind::input};
    OperatorType operation{OperatorType::add};
    std::vector<NodeId> inputs;
    std::optional<Tensor> constant;
    std::optional<Shape> declared_shape;
};

class Graph {
  public:
    explicit Graph(ResourceLimits limits = {}) : limits_(limits) {}

    Result<NodeId> add_input(std::string name, std::optional<Shape> declared_shape = std::nullopt);
    Result<NodeId> add_constant(std::string name, Tensor tensor);
    Result<NodeId> add_operation(std::string name, OperatorType operation, std::vector<NodeId> inputs);
    Status set_outputs(std::vector<NodeId> outputs);

    [[nodiscard]] std::span<const Node> nodes() const noexcept {
        return nodes_;
    }
    [[nodiscard]] std::span<const NodeId> outputs() const noexcept {
        return outputs_;
    }
    [[nodiscard]] const Node *find(NodeId id) const noexcept;
    [[nodiscard]] const Node *find(std::string_view name) const noexcept;
    [[nodiscard]] std::size_t input_count() const noexcept;
    [[nodiscard]] const ResourceLimits &limits() const noexcept {
        return limits_;
    }

    Result<std::vector<NodeId>> topological_order() const;
    Status validate() const;

  private:
    Result<NodeId> insert_node(Node node);

    ResourceLimits limits_;
    NodeId next_id_{1};
    std::vector<Node> nodes_;
    std::vector<NodeId> outputs_;
    std::unordered_map<NodeId, std::size_t> id_index_;
    std::unordered_map<std::string, NodeId> name_index_;
};

} // namespace inferx
