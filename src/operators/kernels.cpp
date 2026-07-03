#include "inferx/operators/kernels.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace inferx::ops {

namespace {

Status require_float32(const Tensor &tensor) {
    if (tensor.data_type() != DataType::float32) {
        return fail(ErrorCode::type_mismatch, "operator currently supports float32 tensors only");
    }
    return {};
}

} // namespace

Result<Tensor> add(const Tensor &lhs, const Tensor &rhs, const ResourceLimits &limits) {
    if (auto status = require_float32(lhs); !status)
        return std::unexpected(status.error());
    if (auto status = require_float32(rhs); !status)
        return std::unexpected(status.error());
    if (lhs.shape() != rhs.shape()) {
        return fail(ErrorCode::invalid_shape, "add requires identical tensor shapes");
    }

    auto output = Tensor::create(lhs.shape(), DataType::float32, limits);
    if (!output)
        return std::unexpected(output.error());
    auto left = lhs.data<float>();
    auto right = rhs.data<float>();
    auto destination = output->mutable_data<float>();
    if (!left)
        return std::unexpected(left.error());
    if (!right)
        return std::unexpected(right.error());
    if (!destination)
        return std::unexpected(destination.error());

    for (std::size_t i = 0; i < left->size(); ++i) {
        (*destination)[i] = (*left)[i] + (*right)[i];
    }
    return output;
}

Result<Tensor> relu(const Tensor &input, const ResourceLimits &limits) {
    if (auto status = require_float32(input); !status)
        return std::unexpected(status.error());
    auto output = Tensor::create(input.shape(), DataType::float32, limits);
    if (!output)
        return std::unexpected(output.error());
    auto source = input.data<float>();
    auto destination = output->mutable_data<float>();
    if (!source)
        return std::unexpected(source.error());
    if (!destination)
        return std::unexpected(destination.error());

    std::transform(source->begin(), source->end(), destination->begin(),
                   [](float value) { return std::max(0.0F, value); });
    return output;
}

Result<Tensor> softmax(const Tensor &input, const ResourceLimits &limits) {
    if (auto status = require_float32(input); !status)
        return std::unexpected(status.error());
    if (input.shape().rank() == 0 || input.element_count() == 0) {
        return fail(ErrorCode::invalid_shape, "softmax requires a non-empty tensor");
    }

    auto output = Tensor::create(input.shape(), DataType::float32, limits);
    if (!output)
        return std::unexpected(output.error());
    auto source = input.data<float>();
    auto destination = output->mutable_data<float>();
    if (!source)
        return std::unexpected(source.error());
    if (!destination)
        return std::unexpected(destination.error());

    const auto dimensions = input.shape().dimensions();
    const std::size_t width = dimensions.back();
    if (width == 0)
        return fail(ErrorCode::invalid_shape, "softmax axis cannot be empty");
    const std::size_t rows = input.element_count() / width;

    for (std::size_t row = 0; row < rows; ++row) {
        const std::size_t offset = row * width;
        const float maximum =
            *std::max_element(source->begin() + static_cast<std::ptrdiff_t>(offset),
                              source->begin() + static_cast<std::ptrdiff_t>(offset + width));
        double sum = 0.0;
        for (std::size_t column = 0; column < width; ++column) {
            const float value = std::exp((*source)[offset + column] - maximum);
            (*destination)[offset + column] = value;
            sum += static_cast<double>(value);
        }
        if (sum <= std::numeric_limits<double>::min()) {
            return fail(ErrorCode::internal_error, "softmax normalisation underflow");
        }
        for (std::size_t column = 0; column < width; ++column) {
            (*destination)[offset + column] =
                static_cast<float>(static_cast<double>((*destination)[offset + column]) / sum);
        }
    }
    return output;
}

Result<Tensor> matmul(const Tensor &lhs, const Tensor &rhs, const ResourceLimits &limits) {
    if (auto status = require_float32(lhs); !status)
        return std::unexpected(status.error());
    if (auto status = require_float32(rhs); !status)
        return std::unexpected(status.error());
    if (lhs.shape().rank() != 2 || rhs.shape().rank() != 2) {
        return fail(ErrorCode::invalid_shape, "matmul requires rank-2 tensors");
    }

    const auto left_dims = lhs.shape().dimensions();
    const auto right_dims = rhs.shape().dimensions();
    const std::size_t m = left_dims[0];
    const std::size_t k = left_dims[1];
    const std::size_t right_k = right_dims[0];
    const std::size_t n = right_dims[1];
    if (k != right_k) {
        return fail(ErrorCode::invalid_shape, "matmul inner dimensions do not match");
    }

    auto shape = Shape::create({m, n}, limits);
    if (!shape)
        return std::unexpected(shape.error());
    auto output = Tensor::create(*shape, DataType::float32, limits);
    if (!output)
        return std::unexpected(output.error());

    auto left = lhs.data<float>();
    auto right = rhs.data<float>();
    auto destination = output->mutable_data<float>();
    if (!left)
        return std::unexpected(left.error());
    if (!right)
        return std::unexpected(right.error());
    if (!destination)
        return std::unexpected(destination.error());

    // Cache-friendly i-k-j ordering. A SIMD/backend abstraction can replace this kernel later.
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t p = 0; p < k; ++p) {
            const float left_value = (*left)[i * k + p];
            for (std::size_t j = 0; j < n; ++j) {
                (*destination)[i * n + j] += left_value * (*right)[p * n + j];
            }
        }
    }
    return output;
}

} // namespace inferx::ops
