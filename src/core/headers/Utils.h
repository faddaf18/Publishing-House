#pragma once
                                             
#include <cstddef>
#include <algorithm>
#include <ranges>
#include <cstdint>
#include <array>
#include <chrono>
#include <ctime>
#include <format>
#include <string>
#include <string_view>
#include <vector>
#include "core/headers/EnumUtils.h"

namespace util {

                                                                                   
inline std::string todayIso() {
    std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    return std::format("{:04}-{:02}-{:02}", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}

                                                                     
                                                  
inline std::byte asByte(char value) noexcept {
    return static_cast<std::byte>(static_cast<unsigned char>(value));
}

inline unsigned char byteValue(std::byte value) noexcept {
    return std::to_integer<unsigned char>(value);
}

inline unsigned byteBits(std::byte value) noexcept {
    return std::to_integer<unsigned>(value);
}

// Проверяет наличие значения в диапазоне (аналог std::ranges::contains из C++23).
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

                                        
inline std::string sha256Hex(std::string_view data) {
    static const std::array<std::uint32_t, 64> k = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    std::array<std::uint32_t, 8> h = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                          0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::vector<std::byte> msg;
    msg.reserve(data.size() + 72);
    for (const unsigned char value : data) {
        msg.push_back(static_cast<std::byte>(value));
    }
    const std::uint64_t bitLen = static_cast<std::uint64_t>(msg.size()) * 8;
    msg.push_back(std::byte{0x80});
    while (msg.size() % 64 != 56) msg.push_back(std::byte{0});
    for (int i = 7; i >= 0; --i) {
        msg.push_back(static_cast<std::byte>(static_cast<unsigned char>(bitLen >> (i * 8))));
    }

    auto rotr = [](std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    for (std::size_t chunk = 0; chunk < msg.size(); chunk += 64) {
        std::array<std::uint32_t, 64> w{};
        for (int i = 0; i < 16; ++i)
            w[i] = (static_cast<std::uint32_t>(byteValue(msg[chunk + 4 * i])) << 24) |
                   (static_cast<std::uint32_t>(byteValue(msg[chunk + 4 * i + 1])) << 16) |
                   (static_cast<std::uint32_t>(byteValue(msg[chunk + 4 * i + 2])) << 8) |
                   static_cast<std::uint32_t>(byteValue(msg[chunk + 4 * i + 3]));
        for (int i = 16; i < 64; ++i) {
            std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = h[0];
        std::uint32_t b = h[1];
        std::uint32_t c = h[2];
        std::uint32_t d = h[3];
        std::uint32_t e = h[4];
        std::uint32_t f = h[5];
        std::uint32_t g = h[6];
        std::uint32_t hh = h[7];
        for (int i = 0; i < 64; ++i) {
            const std::uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const std::uint32_t choice = (e & f) ^ (~e & g);
            const std::uint32_t t1 = hh + s1 + choice + k[i] + w[i];
            const std::uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const std::uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
            const std::uint32_t t2 = s0 + majority;
            hh = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
        h[5] += f;
        h[6] += g;
        h[7] += hh;
    }
    std::string out;
    out.reserve(64);
    for (const auto word : h) out += std::format("{:08x}", word);
    return out;
}

                                                          
inline std::string hashPassword(std::string_view login, std::string_view password) {
    return sha256Hex(std::format("{}:{}", login, password));
}

                                                                        
                                                                                      
                                                                                  
inline std::string normalizePhone(const std::string& s) {
    std::string digits;
    for (char c : s) {
        if (c >= '0' && c <= '9') digits += c;
        else if (c != '+' && c != '(' && c != ')' && c != '-' && c != ' ') return "";
    }
    std::string national;
    if (digits.size() == 12 && digits.compare(0, 3, "375") == 0) national = digits.substr(3);
    else if (digits.size() == 11 && digits.compare(0, 2, "80") == 0) national = digits.substr(2);
    else if (digits.size() == 9) national = digits;
    else return "";
    return "+375 " + national.substr(0, 2) + " " + national.substr(2, 3) + "-" +
           national.substr(5, 2) + "-" + national.substr(7, 2);
}

                                                                                    
inline std::string formatPhone(const std::string& s) {
    std::string n = normalizePhone(s);
    return n.empty() ? s : n;
}

inline bool isValidPhone(const std::string& s) { return !normalizePhone(s).empty(); }

                                              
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

                                                 
inline bool parseIsoDate(const std::string& s, int& y, int& m, int& d) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (std::size_t i : {0u, 1u, 2u, 3u, 5u, 6u, 8u, 9u})
        if (s[i] < '0' || s[i] > '9') return false;
    y = std::stoi(s.substr(0, 4));
    m = std::stoi(s.substr(5, 2));
    d = std::stoi(s.substr(8, 2));
    return m >= 1 && m <= 12 && d >= 1 && d <= 31;
}

                                                        
inline long daysFromCivil(int y, int m, int d) {
    y -= (m <= 2 ? 1 : 0);
    const long era = (y >= 0 ? y : y - 399) / 400;
    const auto yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153u * static_cast<unsigned>(m > 2 ? m - 3 : m + 9) + 2) / 5 + static_cast<unsigned>(d) - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long>(doe) - 719468;
}

                                                                                         
inline long daysBetween(const std::string& a, const std::string& b) {
    int y1;
    int m1;
    int d1;
    int y2;
    int m2;
    int d2;
    if (!parseIsoDate(a, y1, m1, d1) || !parseIsoDate(b, y2, m2, d2)) return 0;
    return daysFromCivil(y2, m2, d2) - daysFromCivil(y1, m1, d1);
}

                           
inline std::string isoToRu(const std::string& s) {
    if (s.size() != 10) return s;
    return s.substr(8, 2) + "." + s.substr(5, 2) + "." + s.substr(0, 4);
}

                     
inline std::string formatMoney(double v) {
    std::string s = std::format("{:.2f}", v < 0 ? -v : v);
    const std::size_t dot = s.find('.');
    const std::string intPart = s.substr(0, dot);
    const std::string frac = s.substr(dot + 1);
    std::string out;
    for (std::size_t i = 0; i < intPart.size(); ++i) {
        if (i > 0 && (intPart.size() - i) % 3 == 0) out += ' ';
        out += intPart[i];
    }
    return std::string(v < 0 ? "-" : "") + out + "," + frac;
}

                                                         
inline void civilFromDays(long z, int& y, int& m, int& d) {
    z += 719468;
    const long era = (z >= 0 ? z : z - 146096) / 146097;
    const auto doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long yy = static_cast<long>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    y = static_cast<int>(yy + (m <= 2 ? 1 : 0));
}

inline std::string addDays(const std::string& iso, long n) {
    int y;
    int m;
    int d;
    if (!parseIsoDate(iso, y, m, d)) return iso;
    civilFromDays(daysFromCivil(y, m, d) + n, y, m, d);
    return std::format("{:04}-{:02}-{:02}", y, m, d);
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

}                  
