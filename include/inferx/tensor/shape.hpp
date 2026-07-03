#pragma once

#include "inferx/core/checked_math.hpp"
#include "inferx/core/resource_limits.hpp"

#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace inferx {

class Shape {
  public:
    Shape() = default;

    static Result<Shape> create(std::vector<std::size_t> dimensions, const ResourceLimits &limits = {});

    [[nodiscard]] std::span<const std::size_t> dimensions() const noexcept {
        return dimensions_;
    }
    [[nodiscard]] std::span<const std::size_t> strides() const noexcept {
        return strides_;
    }
    [[nodiscard]] std::size_t rank() const noexcept {
        return dimensions_.size();
    }
    [[nodiscard]] std::size_t element_count() const noexcept {
        return element_count_;
    }
    [[nodiscard]] bool empty() const noexcept {
        return element_count_ == 0;
    }
    [[nodiscard]] std::string to_string() const;

    friend bool operator==(const Shape &, const Shape &) = default;

  private:
    std::vector<std::size_t> dimensions_;
    std::vector<std::size_t> strides_;
    std::size_t element_count_{0};
};

} // namespace inferx
