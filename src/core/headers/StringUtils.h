#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <algorithm>
#include <ranges>
#include "core/headers/ByteUtils.h"
namespace util {

template <std::ranges::input_range Range, typename Value>
bool containsValue(const Range& range, const Value& value) {
    return std::ranges::any_of(range, [&value](const auto& item) { return item == value; });
}

// Аналог std::string::contains из C++23, доступный в режиме C++20.
inline bool contains(std::string_view text, std::string_view needle) {
    return needle.empty() || !std::ranges::search(text, needle).empty();
}

inline std::string toLowerUtf8(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size();) {
        const std::byte lead = asByte(s[i]);
        const unsigned char c = byteValue(lead);
        if (c < 0x80) {
            out += (c >= 'A' && c <= 'Z') ? static_cast<char>(c + 32) : static_cast<char>(c);
            ++i;
        } else if ((lead & std::byte{0xE0}) == std::byte{0xC0} && i + 1 < s.size()) {
            const std::byte continuation = asByte(s[i + 1]);
            unsigned cp = ((byteBits(lead) & 0x1Fu) << 6) | (byteBits(continuation) & 0x3Fu);
            if (cp >= 0x0410 && cp <= 0x042F) cp += 0x20;                     
            else if (cp >= 0x0400 && cp <= 0x040F) cp += 0x50;             
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
            i += 2;
        } else {
            out += s[i];
            ++i;
        }
    }
    return out;
}


                                                                                     
                                                                                      
                                              
inline std::string htmlEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default: out += c;
        }
    }
    return out;
}

} // namespace util
