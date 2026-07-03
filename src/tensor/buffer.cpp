#include "inferx/tensor/buffer.hpp"

#include <algorithm>
#include <cstring>
#include <new>
#include <utility>

namespace inferx {

AlignedBuffer::~AlignedBuffer() {
    if (data_ != nullptr) {
        ::operator delete(data_, std::align_val_t{alignment_});
    }
}

AlignedBuffer::AlignedBuffer(AlignedBuffer &&other) noexcept
    : data_(std::exchange(other.data_, nullptr)), size_(std::exchange(other.size_, 0)),
      alignment_(other.alignment_) {}

AlignedBuffer &AlignedBuffer::operator=(AlignedBuffer &&other) noexcept {
    if (this == &other)
        return *this;
    if (data_ != nullptr) {
        ::operator delete(data_, std::align_val_t{alignment_});
    }
    data_ = std::exchange(other.data_, nullptr);
    size_ = std::exchange(other.size_, 0);
    alignment_ = other.alignment_;
    return *this;
}

Result<std::shared_ptr<AlignedBuffer>> AlignedBuffer::allocate(std::size_t bytes, std::size_t alignment) {
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        return fail(ErrorCode::invalid_argument, "alignment must be a non-zero power of two");
    }

    auto buffer = std::shared_ptr<AlignedBuffer>(new AlignedBuffer());
    buffer->size_ = bytes;
    buffer->alignment_ = alignment;

    if (bytes == 0)
        return buffer;

    try {
        buffer->data_ = static_cast<std::byte *>(::operator new(bytes, std::align_val_t{alignment}));
        std::memset(buffer->data_, 0, bytes);
    } catch (const std::bad_alloc &) {
        return fail(ErrorCode::resource_limit, "tensor buffer allocation failed");
    }
    return buffer;
}

} // namespace inferx
