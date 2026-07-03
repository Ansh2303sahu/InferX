#pragma once

#include "inferx/core/error.hpp"

#include <cstdint>
#include <string_view>

namespace inferx {

enum class OperatorType : std::uint8_t { add, relu, softmax, matmul };

constexpr std::string_view to_string(OperatorType type) noexcept {
    switch (type) {
    case OperatorType::add:
        return "add";
    case OperatorType::relu:
        return "relu";
    case OperatorType::softmax:
        return "softmax";
    case OperatorType::matmul:
        return "matmul";
    }
    return "unknown";
}

inline Result<OperatorType> parse_operator_type(std::string_view value) {
    if (value == "add")
        return OperatorType::add;
    if (value == "relu")
        return OperatorType::relu;
    if (value == "softmax")
        return OperatorType::softmax;
    if (value == "matmul")
        return OperatorType::matmul;
    return fail(ErrorCode::unsupported_operator, "unsupported operator: " + std::string(value));
}

} // namespace inferx
