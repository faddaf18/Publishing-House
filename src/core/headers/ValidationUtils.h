#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <algorithm>
#include <ranges>
#include "core/headers/ByteUtils.h"
namespace util {

inline bool isValidName(const std::string& s, std::size_t maxLen = 40) {
    if (s.empty()) return false;
    bool prevLetter = false;
    std::size_t count = 0;
    for (std::size_t i = 0; i < s.size();) {
        const std::byte lead = asByte(s[i]);
        const unsigned char c = byteValue(lead);
        unsigned cp;
        if (c < 0x80) {
            cp = c;
            i += 1;
        } else if ((lead & std::byte{0xE0}) == std::byte{0xC0} && i + 1 < s.size() &&
                   (asByte(s[i + 1]) & std::byte{0xC0}) == std::byte{0x80}) {
            cp = ((byteBits(lead) & 0x1Fu) << 6) | (byteBits(asByte(s[i + 1])) & 0x3Fu);
            i += 2;
        } else {
            return false;                                      
        }
        ++count;
        const bool letter = (cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') ||
                            (cp >= 0x0400 && cp <= 0x04FF);
        if (letter) {
            prevLetter = true;
        } else if (cp == ' ' || cp == '-' || cp == '\'') {
            if (!prevLetter) return false;
            prevLetter = false;
        } else {
            return false;
        }
    }
    return prevLetter && count <= maxLen;
}

                                                                               
inline bool isValidTitle(std::string_view s, std::size_t maxLen = 300) {
    if (s.empty() || s.size() > maxLen) return false;
    return std::ranges::none_of(s, [](unsigned char c) { return c < 0x20 || c == 0x7F; });
}

inline bool isAsciiLetter(char value) noexcept {
    return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z');
}

inline bool isValidEmailLocalPart(std::string_view localPart) {
    const auto isAllowed = [](char value) {
        return isAsciiLetter(value) || (value >= '0' && value <= '9') ||
               value == '.' || value == '_' || value == '%' || value == '+' || value == '-';
    };
    return !localPart.empty() && std::ranges::all_of(localPart, isAllowed);
}

inline bool isValidEmailDomain(std::string_view domain) {
    if (const auto isAllowed = [](char value) {
            return isAsciiLetter(value) || (value >= '0' && value <= '9') || value == '.' || value == '-';
        };
        !std::ranges::all_of(domain, isAllowed)) {
        return false;
    }
    const std::size_t lastDot = domain.rfind('.');
    if (lastDot == std::string_view::npos || lastDot == 0 || domain.size() - lastDot - 1 < 2) {
        return false;
    }
    return std::ranges::all_of(domain.substr(lastDot + 1), isAsciiLetter);
}

inline bool isValidEmail(std::string_view email) {
    if (std::ranges::count(email, '@') != 1 || email.front() == '@') return false;
    const std::size_t at = email.find('@');
    return isValidEmailLocalPart(email.substr(0, at)) && isValidEmailDomain(email.substr(at + 1));
}

inline std::size_t utf8SequenceLength(const std::string& value, std::size_t offset) {
    const auto first = static_cast<unsigned char>(value[offset]);
    std::size_t length = 0;
    if (first >= 0xC2 && first <= 0xDF) length = 2;
    else if (first >= 0xE0 && first <= 0xEF) length = 3;
    else if (first >= 0xF0 && first <= 0xF4) length = 4;
    if (length == 0 || offset + length > value.size()) return 0;
    for (std::size_t index = 1; index < length; ++index) {
        if ((asByte(value[offset + index]) & std::byte{0xC0}) != std::byte{0x80}) return 0;
    }
    if (const auto second = static_cast<unsigned char>(value[offset + 1]);
        (first == 0xE0 && second < 0xA0) || (first == 0xED && second >= 0xA0) ||
        (first == 0xF0 && second < 0x90) || (first == 0xF4 && second >= 0x90)) {
        return 0;
    }
    return length;
}

                                         
inline bool isValidLogin(const std::string& value) {
    if (value.empty() || value.size() > 60) return false;                           
    for (std::size_t index = 0; index < value.size();) {
        if (const auto current = static_cast<unsigned char>(value[index]); current < 0x80) {
            if (const bool latinOrDigit = (current >= 'A' && current <= 'Z') ||
                                          (current >= 'a' && current <= 'z') ||
                                          (current >= '0' && current <= '9');
                !latinOrDigit && current != '.' && current != '_' && current != '-') {
                return false;
            }
            ++index;
            continue;
        }
        const std::size_t sequenceLength = utf8SequenceLength(value, index);
        if (sequenceLength == 0) return false;
        index += sequenceLength;
    }
    return true;
}

} // namespace util
