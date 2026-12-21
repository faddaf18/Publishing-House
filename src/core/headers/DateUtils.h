#pragma once
#include <chrono>
#include <ctime>
#include <format>
#include <string>
#include <string_view>
#include <initializer_list>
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

} // namespace util
