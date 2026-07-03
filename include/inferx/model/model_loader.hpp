#pragma once

#include "inferx/core/resource_limits.hpp"
#include "inferx/model/model.hpp"

#include <filesystem>

namespace inferx {

// Strict loader for InferX's auditable text format. The ONNX adapter is a separate extension point.
class ModelLoader {
  public:
    explicit ModelLoader(ResourceLimits limits = {}) : limits_(limits) {}

    Result<std::shared_ptr<Model>> load(const std::filesystem::path &path) const;

  private:
    ResourceLimits limits_;
};

} // namespace inferx
