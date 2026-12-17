#pragma once
// Небольшие вспомогательные функции (без Qt)
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

namespace util {

// Текущая дата в формате yyyy-MM-dd (строки в таком формате сравниваются как даты)
inline std::string todayIso() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tm);
    return buf;
}

// Приведение UTF-8 строки к нижнему регистру (латиница и кириллица),
// чтобы поиск по названию не зависел от регистра.
inline std::string toLowerUtf8(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out += (c >= 'A' && c <= 'Z') ? static_cast<char>(c + 32) : static_cast<char>(c);
            ++i;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
            unsigned cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
            if (cp >= 0x0410 && cp <= 0x042F) cp += 0x20;        // А-Я -> а-я
            else if (cp >= 0x0400 && cp <= 0x040F) cp += 0x50;   // Ё и др.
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


// Допустимое имя/фамилия/отчество/жанр: только буквы (латиница и кириллица), пробел,
// дефис и апостроф. Разделитель обязан стоять между буквами (не в начале, не в конце,
// не два подряд). Длина — до maxLen символов.
inline bool isValidName(const std::string& s, std::size_t maxLen = 40) {
    if (s.empty()) return false;
    bool prevLetter = false;
    std::size_t count = 0;
    for (std::size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        unsigned cp;
        if (c < 0x80) {
            cp = c;
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < s.size() &&
                   (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) {
            cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
            i += 2;
        } else {
            return false;   // любые другие символы недопустимы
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

// Название издания: не пусто, не длиннее maxLen байт, без управляющих символов
inline bool isValidTitle(const std::string& s, std::size_t maxLen = 300) {
    if (s.empty() || s.size() > maxLen) return false;
    for (unsigned char c : s)
        if (c < 0x20 || c == 0x7F) return false;
    return true;
}

// ---------- Пароли: SHA-256 ----------
inline std::string sha256Hex(const std::string& data) {
    static const std::uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    std::uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                          0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::vector<unsigned char> msg(data.begin(), data.end());
    const std::uint64_t bitLen = static_cast<std::uint64_t>(msg.size()) * 8;
    msg.push_back(0x80);
    while (msg.size() % 64 != 56) msg.push_back(0);
    for (int i = 7; i >= 0; --i) msg.push_back(static_cast<unsigned char>(bitLen >> (i * 8)));

    auto rotr = [](std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    for (std::size_t chunk = 0; chunk < msg.size(); chunk += 64) {
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (static_cast<std::uint32_t>(msg[chunk + 4 * i]) << 24) |
                   (static_cast<std::uint32_t>(msg[chunk + 4 * i + 1]) << 16) |
                   (static_cast<std::uint32_t>(msg[chunk + 4 * i + 2]) << 8) |
                   static_cast<std::uint32_t>(msg[chunk + 4 * i + 3]);
        for (int i = 16; i < 64; ++i) {
            std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            std::uint32_t ch = (e & f) ^ (~e & g);
            std::uint32_t t1 = hh + S1 + ch + k[i] + w[i];
            std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            std::uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    char buf[9];
    std::string out;
    for (int i = 0; i < 8; ++i) {
        std::snprintf(buf, sizeof(buf), "%08x", static_cast<unsigned>(h[i]));
        out += buf;
    }
    return out;
}

// В базе хранится не пароль, а хеш от пары «логин:пароль»
inline std::string hashPassword(const std::string& login, const std::string& password) {
    return sha256Hex(login + ":" + password);
}

// ---------- Телефон: всегда один формат «+375 29 123-45-67» ----------
// Принимает «+375291234567», «80291234567», «291234567», «375 (29) 123-45-67» и т. п.
// Возвращает пустую строку, если это не белорусский номер из 9 национальных цифр.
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

// Для отображения: если номер распознан — единый формат, иначе строка без изменений
inline std::string formatPhone(const std::string& s) {
    std::string n = normalizePhone(s);
    return n.empty() ? s : n;
}

inline bool isValidPhone(const std::string& s) { return !normalizePhone(s).empty(); }

// ---------- Email: name@domain.xx ----------
inline bool isValidEmail(const std::string& s) {
    const std::size_t at = s.find('@');
    if (at == std::string::npos || at == 0 || s.find('@', at + 1) != std::string::npos) return false;
    auto okLocal = [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
               c == '.' || c == '_' || c == '%' || c == '+' || c == '-';
    };
    auto okDomain = [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
               c == '.' || c == '-';
    };
    for (std::size_t i = 0; i < at; ++i) if (!okLocal(s[i])) return false;
    const std::string domain = s.substr(at + 1);
    for (char c : domain) if (!okDomain(c)) return false;
    const std::size_t dot = domain.rfind('.');
    if (dot == std::string::npos || dot == 0 || domain.size() - dot - 1 < 2) return false;
    for (std::size_t i = dot + 1; i < domain.size(); ++i) {
        char c = domain[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) return false;
    }
    return true;
}

// ---------- Логин сотрудника ----------
inline bool isValidLogin(const std::string& s) {
    if (s.empty() || s.size() > 60) return false; // до 30 символов Unicode (UTF-8 может занимать несколько байт)
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')) return false;
            ++i;
            continue;
        }
        // Разрешаем корректные многобайтовые символы UTF-8 (кириллица и другие алфавиты).
        std::size_t count = (c >= 0xC2 && c <= 0xDF) ? 2 :
                            (c >= 0xE0 && c <= 0xEF) ? 3 :
                            (c >= 0xF0 && c <= 0xF4) ? 4 : 0;
        if (count == 0 || i + count > s.size()) return false;
        for (std::size_t j = 1; j < count; ++j)
            if ((static_cast<unsigned char>(s[i + j]) & 0xC0) != 0x80) return false;
        i += count;
    }
    return true;
}

// ---------- Даты (формат yyyy-MM-dd) ----------
inline bool parseIsoDate(const std::string& s, int& y, int& m, int& d) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (std::size_t i : {0u, 1u, 2u, 3u, 5u, 6u, 8u, 9u})
        if (s[i] < '0' || s[i] > '9') return false;
    y = std::stoi(s.substr(0, 4));
    m = std::stoi(s.substr(5, 2));
    d = std::stoi(s.substr(8, 2));
    return m >= 1 && m <= 12 && d >= 1 && d <= 31;
}

// Число дней от 1970-01-01 (алгоритм «days from civil»)
inline long daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    const long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153u * static_cast<unsigned>(m > 2 ? m - 3 : m + 9) + 2) / 5 + static_cast<unsigned>(d) - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long>(doe) - 719468;
}

// Сколько дней от даты a до даты b (отрицательно, если b раньше a); 0 при ошибке формата
inline long daysBetween(const std::string& a, const std::string& b) {
    int y1, m1, d1, y2, m2, d2;
    if (!parseIsoDate(a, y1, m1, d1) || !parseIsoDate(b, y2, m2, d2)) return 0;
    return daysFromCivil(y2, m2, d2) - daysFromCivil(y1, m1, d1);
}

// 2022-02-01 -> 01.02.2022
inline std::string isoToRu(const std::string& s) {
    if (s.size() != 10) return s;
    return s.substr(8, 2) + "." + s.substr(5, 2) + "." + s.substr(0, 4);
}

// 1200 -> «1 200,00»
inline std::string formatMoney(double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.2f", v < 0 ? -v : v);
    std::string s = buf;
    const std::size_t dot = s.find('.');
    std::string intPart = s.substr(0, dot), frac = s.substr(dot + 1), out;
    for (std::size_t i = 0; i < intPart.size(); ++i) {
        if (i > 0 && (intPart.size() - i) % 3 == 0) out += ' ';
        out += intPart[i];
    }
    return std::string(v < 0 ? "-" : "") + out + "," + frac;
}

// Дата, сдвинутая на n дней (n может быть отрицательным)
inline void civilFromDays(long z, int& y, int& m, int& d) {
    z += 719468;
    const long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long yy = static_cast<long>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    y = static_cast<int>(yy + (m <= 2 ? 1 : 0));
}

inline std::string addDays(const std::string& iso, long n) {
    int y, m, d;
    if (!parseIsoDate(iso, y, m, d)) return iso;
    civilFromDays(daysFromCivil(y, m, d) + n, y, m, d);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
    return buf;
}

// Экранирование текста для вставки в HTML (отчёты и PDF)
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
