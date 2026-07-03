#pragma once

#include "inferx/core/error.hpp"

#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace inferx::security {

Result<std::string> sha256_hex(std::span<const std::byte> input);
Result<std::string> sha256_file(const std::string &path, std::size_t max_bytes);
Result<std::string> random_token(std::size_t bytes = 32);
bool constant_time_equal(std::string_view lhs, std::string_view rhs) noexcept;

} // namespace inferx::security
