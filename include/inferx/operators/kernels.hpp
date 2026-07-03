#pragma once

#include "inferx/core/resource_limits.hpp"
#include "inferx/tensor/tensor.hpp"

#include <span>

namespace inferx::ops {

Result<Tensor> add(const Tensor &lhs, const Tensor &rhs, const ResourceLimits &limits = {});

Result<Tensor> relu(const Tensor &input, const ResourceLimits &limits = {});

Result<Tensor> softmax(const Tensor &input, const ResourceLimits &limits = {});

Result<Tensor> matmul(const Tensor &lhs, const Tensor &rhs, const ResourceLimits &limits = {});

} // namespace inferx::ops
