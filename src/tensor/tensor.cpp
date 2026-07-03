#include "inferx/tensor/tensor.hpp"

namespace inferx {

Result<Tensor> Tensor::create(Shape shape, DataType type, const ResourceLimits &limits) {
    auto bytes = checked_multiply(shape.element_count(), data_type_size(type));
    if (!bytes)
        return std::unexpected(bytes.error());
    if (*bytes > limits.max_tensor_bytes) {
        return fail(ErrorCode::resource_limit, "tensor exceeds configured byte limit");
    }

    auto buffer = AlignedBuffer::allocate(*bytes);
    if (!buffer)
        return std::unexpected(buffer.error());

    Tensor tensor;
    tensor.shape_ = std::move(shape);
    tensor.type_ = type;
    tensor.buffer_ = std::move(*buffer);
    tensor.byte_size_ = *bytes;
    return tensor;
}

Result<Tensor> Tensor::reshape(Shape new_shape) const {
    if (!buffer_)
        return fail(ErrorCode::internal_error, "cannot reshape an uninitialised tensor");
    if (new_shape.element_count() != element_count()) {
        return fail(ErrorCode::invalid_shape, "reshape must preserve element count");
    }
    Tensor output = *this;
    output.shape_ = std::move(new_shape);
    return output;
}

Result<Tensor> Tensor::clone(const ResourceLimits &limits) const {
    auto output = create(shape_, type_, limits);
    if (!output)
        return std::unexpected(output.error());
    if (byte_size_ != 0) {
        std::memcpy(output->buffer_->data(), buffer_->data() + offset_, byte_size_);
    }
    return output;
}

} // namespace inferx
