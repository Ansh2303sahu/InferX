#pragma once

#include "inferx/core/error.hpp"

#include <cstddef>
#include <memory>

namespace inferx {

class AlignedBuffer {
  public:
    AlignedBuffer() = default;
    ~AlignedBuffer();

    AlignedBuffer(const AlignedBuffer &) = delete;
    AlignedBuffer &operator=(const AlignedBuffer &) = delete;

    AlignedBuffer(AlignedBuffer &&other) noexcept;
    AlignedBuffer &operator=(AlignedBuffer &&other) noexcept;

    static Result<std::shared_ptr<AlignedBuffer>> allocate(std::size_t bytes, std::size_t alignment = 64);

    [[nodiscard]] std::byte *data() noexcept {
        return data_;
    }
    [[nodiscard]] const std::byte *data() const noexcept {
        return data_;
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return size_;
    }
    [[nodiscard]] std::size_t alignment() const noexcept {
        return alignment_;
    }

  private:
    std::byte *data_{nullptr};
    std::size_t size_{0};
    std::size_t alignment_{64};
};

} // namespace inferx
