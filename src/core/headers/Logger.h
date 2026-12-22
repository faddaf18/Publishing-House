#pragma once

#include <string_view>

class Logger {
public:
    static void setLogFilePath(std::string_view utf8Path) noexcept;
    static void info(std::string_view category, std::string_view message) noexcept;
    static void warning(std::string_view category, std::string_view message) noexcept;
    static void error(std::string_view category, std::string_view message) noexcept;

private:
    static void write(std::string_view level, std::string_view category,
                      std::string_view message) noexcept;
};
