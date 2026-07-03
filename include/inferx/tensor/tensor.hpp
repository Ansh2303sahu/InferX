#pragma once

#include "inferx/core/resource_limits.hpp"
#include "inferx/tensor/buffer.hpp"
#include "inferx/tensor/data_type.hpp"
#include "inferx/tensor/shape.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <span>
#include <type_traits>
#include <vector>

namespace inferx {

class Tensor {
  public:
    Tensor() = default;

    static Result<Tensor> create(Shape shape, DataType type, const ResourceLimits &limits = {});

    template <typename T>
    static Result<Tensor> from_values(Shape shape, std::span<const T> values,
                                      const ResourceLimits &limits = {}) {
        auto tensor = create(std::move(shape), data_type_of_v<T>, limits);
        if (!tensor)
            return std::unexpected(tensor.error());
        if (values.size() != tensor->element_count()) {
            return fail(ErrorCode::invalid_shape, "value count does not match tensor shape");
        }
        auto destination = tensor->template mutable_data<T>();
        if (!destination)
            return std::unexpected(destination.error());
        std::copy(values.begin(), values.end(), destination->begin());
        return tensor;
    }

    [[nodiscard]] const Shape &shape() const noexcept {
        return shape_;
    }
    [[nodiscard]] DataType data_type() const noexcept {
        return type_;
    }
    [[nodiscard]] std::size_t element_count() const noexcept {
        return shape_.element_count();
    }
    [[nodiscard]] std::size_t byte_size() const noexcept {
        return byte_size_;
    }
    [[nodiscard]] bool valid() const noexcept {
        return buffer_ != nullptr;
    }

    template <typename T> Result<std::span<T>> mutable_data() {
        if (data_type_of_v<T> != type_) {
            return fail(ErrorCode::type_mismatch,
                        "requested mutable tensor type does not match storage type");
        }
        if (!buffer_)
            return fail(ErrorCode::internal_error, "tensor has no backing buffer");
        auto *pointer = reinterpret_cast<T *>(buffer_->data() + offset_);
        return std::span<T>{pointer, element_count()};
    }

    template <typename T> Result<std::span<const T>> data() const {
        if (data_type_of_v<T> != type_) {
            return fail(ErrorCode::type_mismatch, "requested tensor type does not match storage type");
        }
        if (!buffer_)
            return fail(ErrorCode::internal_error, "tensor has no backing buffer");
        auto *pointer = reinterpret_cast<const T *>(buffer_->data() + offset_);
        return std::span<const T>{pointer, element_count()};
    }

    Result<Tensor> reshape(Shape new_shape) const;
    Result<Tensor> clone(const ResourceLimits &limits = {}) const;

  private:
    Shape shape_;
    DataType type_{DataType::float32};
    std::shared_ptr<AlignedBuffer> buffer_;
    std::size_t offset_{0};
    std::size_t byte_size_{0};
};

} // namespace inferx
