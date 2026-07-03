#pragma once

#include "inferx/core/error.hpp"
#include "inferx/model/model.hpp"

#include <filesystem>
#include <memory>

namespace inferx::adapters {

// Stable boundary for an ONNX/Protobuf adapter. This repository intentionally keeps
// the core build dependency-light; enable an implementation when ONNX protobufs are supplied.
class OnnxLoader {
  public:
    virtual ~OnnxLoader() = default;
    virtual Result<std::shared_ptr<Model>> load(const std::filesystem::path &path) const = 0;
};

} // namespace inferx::adapters
