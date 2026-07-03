#pragma once

#include "inferx/graph/graph.hpp"

#include <chrono>
#include <memory>
#include <string>

namespace inferx {

struct Model {
    std::string name;
    std::string version;
    std::shared_ptr<const Graph> graph;
    std::string source_digest;
    std::chrono::system_clock::time_point loaded_at{std::chrono::system_clock::now()};
};

} // namespace inferx
