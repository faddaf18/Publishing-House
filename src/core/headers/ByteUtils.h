#pragma once
#include <cstddef>
#include <utility>
namespace util {

inline std::byte asByte(char value) noexcept {
    return static_cast<std::byte>(static_cast<unsigned char>(value));
}

inline unsigned char byteValue(std::byte value) noexcept {
    return std::to_integer<unsigned char>(value);
}

inline unsigned byteBits(std::byte value) noexcept {
    return std::to_integer<unsigned>(value);
}


} // namespace util
