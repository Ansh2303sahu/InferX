#pragma once

#include "inferx/core/error.hpp"

#include <cstddef>
#include <limits>

namespace inferx {

inline Result<std::size_t> checked_add(std::size_t lhs, std::size_t rhs) {
    if (rhs > std::numeric_limits<std::size_t>::max() - lhs) {
        return fail(ErrorCode::overflow, "size addition overflow");
    }
    return lhs + rhs;
}

inline Result<std::size_t> checked_multiply(std::size_t lhs, std::size_t rhs) {
    if (lhs != 0 && rhs > std::numeric_limits<std::size_t>::max() / lhs) {
        return fail(ErrorCode::overflow, "size multiplication overflow");
    }
    return lhs * rhs;
}

} // namespace inferx
