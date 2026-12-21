#pragma once

#include <bit>
#include <type_traits>

namespace util {

// Аналог std::to_underlying из C++23, доступный при сборке в режиме C++20.
// Преобразование выполняется через std::bit_cast: размер перечисления и его
// базового типа совпадает, поэтому значение переносится без изменений.
template <typename Enum>
    requires std::is_enum_v<Enum>
[[nodiscard]] constexpr std::underlying_type_t<Enum> toUnderlying(Enum value) noexcept {
    return std::bit_cast<std::underlying_type_t<Enum>>(value);
}

}  // namespace util
