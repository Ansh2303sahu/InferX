#pragma once

#include "inferx/core/error.hpp"

#include <cstddef>
#include <memory>
#include <span>

namespace inferx {

class MemoryArena {
  public:
    static Result<MemoryArena> create(std::size_t capacity, std::size_t alignment = 64);

    Result<std::span<std::byte>> allocate(std::size_t bytes, std::size_t alignment = 64);
    void reset() noexcept {
        offset_ = 0;
    }
    [[nodiscard]] std::size_t capacity() const noexcept {
        return capacity_;
    }
    [[nodiscard]] std::size_t used() const noexcept {
        return offset_;
    }
    [[nodiscard]] std::size_t peak() const noexcept {
        return peak_;
    }

  private:
    struct Deleter {
        std::size_t alignment{};
        void operator()(std::byte *pointer) const noexcept;
    };

    std::unique_ptr<std::byte, Deleter> memory_{nullptr, Deleter{64}};
    std::size_t capacity_{0};
    std::size_t offset_{0};
    std::size_t peak_{0};
};

} // namespace inferx
