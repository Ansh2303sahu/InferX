#pragma once

#include "inferx/core/error.hpp"
#include "inferx/graph/graph.hpp"

#include <string>
#include <unordered_map>

namespace inferx {

using TensorMap = std::unordered_map<std::string, Tensor>;

class GraphExecutor {
  public:
    Result<TensorMap> execute(const Graph &graph, const TensorMap &inputs) const;
};

} // namespace inferx
