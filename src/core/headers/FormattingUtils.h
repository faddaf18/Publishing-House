#pragma once
#include <string>
#include <string_view>
#include <format>
namespace util {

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

} // namespace util
