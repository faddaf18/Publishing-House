#pragma once
#include <string>
namespace util {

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

} // namespace util
