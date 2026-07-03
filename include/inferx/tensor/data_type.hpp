#pragma once

#include "inferx/core/error.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

namespace inferx {

enum class DataType : std::uint8_t { float32, int32, int64, uint8, int8 };

constexpr std::size_t data_type_size(DataType type) noexcept {
    switch (type) {
    case DataType::float32:
        return sizeof(float);
    case DataType::int32:
        return sizeof(std::int32_t);
    case DataType::int64:
        return sizeof(std::int64_t);
    case DataType::uint8:
        return sizeof(std::uint8_t);
    case DataType::int8:
        return sizeof(std::int8_t);
    }
    return 0;
}

constexpr std::string_view to_string(DataType type) noexcept {
    switch (type) {
    case DataType::float32:
        return "float32";
    case DataType::int32:
        return "int32";
    case DataType::int64:
        return "int64";
    case DataType::uint8:
        return "uint8";
    case DataType::int8:
        return "int8";
    }
    return "unknown";
}

template <typename T> struct data_type_of;

template <> struct data_type_of<float> {
    static constexpr DataType value = DataType::float32;
};
template <> struct data_type_of<std::int32_t> {
    static constexpr DataType value = DataType::int32;
};
template <> struct data_type_of<std::int64_t> {
    static constexpr DataType value = DataType::int64;
};
template <> struct data_type_of<std::uint8_t> {
    static constexpr DataType value = DataType::uint8;
};
template <> struct data_type_of<std::int8_t> {
    static constexpr DataType value = DataType::int8;
};

template <typename T> inline constexpr DataType data_type_of_v = data_type_of<std::remove_cv_t<T>>::value;

inline Result<DataType> parse_data_type(std::string_view value) {
    if (value == "float32")
        return DataType::float32;
    if (value == "int32")
        return DataType::int32;
    if (value == "int64")
        return DataType::int64;
    if (value == "uint8")
        return DataType::uint8;
    if (value == "int8")
        return DataType::int8;
    return fail(ErrorCode::parse_error, "unsupported data type: " + std::string(value));
}

} // namespace inferx
