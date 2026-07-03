#pragma once

#include <expected>
#include <string>
#include <utility>

namespace inferx {

enum class ErrorCode {
    invalid_argument,
    invalid_shape,
    type_mismatch,
    out_of_bounds,
    resource_limit,
    overflow,
    parse_error,
    unsupported_operator,
    model_not_found,
    authentication_failed,
    rate_limited,
    internal_error
};

struct Error {
    ErrorCode code{};
    std::string message;
};

template <typename T> using Result = std::expected<T, Error>;

using Status = Result<void>;

inline std::unexpected<Error> fail(ErrorCode code, std::string message) {
    return std::unexpected(Error{code, std::move(message)});
}

} // namespace inferx
