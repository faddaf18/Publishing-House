#include "core/headers/Logger.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <system_error>

namespace {
namespace fs = std::filesystem;

std::mutex& loggerMutex() {
    static std::mutex mutex;
    return mutex;
}

fs::path& loggerPath() {
    static fs::path path = fs::path("logs") / "publishing_house.log";
    return path;
}

std::tm safeLocalTime(const std::time_t& value) {
    std::tm result{};
#if defined(_WIN32)
    localtime_s(&result, &value);
#else
    localtime_r(&value, &result);
#endif
    return result;
}

std::tm safeUtcTime(const std::time_t& value) {
    std::tm result{};
#if defined(_WIN32)
    gmtime_s(&result, &value);
#else
    gmtime_r(&value, &result);
#endif
    return result;
}

long timezoneOffsetSeconds(const std::tm& localTime, const std::tm& utcTime) {
    std::tm localCopy = localTime;
    std::tm utcCopy = utcTime;
    utcCopy.tm_isdst = localTime.tm_isdst;
    const std::time_t localAsEpoch = std::mktime(&localCopy);
    const std::time_t utcAsLocalEpoch = std::mktime(&utcCopy);
    if (localAsEpoch == static_cast<std::time_t>(-1) ||
        utcAsLocalEpoch == static_cast<std::time_t>(-1)) {
        return 0L;
    }
    return static_cast<long>(std::difftime(localAsEpoch, utcAsLocalEpoch));
}

std::string timestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto wholeSeconds = std::chrono::floor<std::chrono::seconds>(now);
    const std::time_t nowTime = std::chrono::system_clock::to_time_t(wholeSeconds);
    const std::tm localTime = safeLocalTime(nowTime);
    const std::tm utcTime = safeUtcTime(nowTime);
    const long offset = timezoneOffsetSeconds(localTime, utcTime);
    const long absoluteOffset = offset < 0 ? -offset : offset;
    const long offsetHours = absoluteOffset / 3600L;
    const long offsetMinutes = (absoluteOffset % 3600L) / 60L;
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - wholeSeconds).count();

    std::ostringstream output;
    output << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S")
           << '.' << std::setw(3) << std::setfill('0') << milliseconds
           << (offset < 0 ? '-' : '+')
           << std::setw(2) << std::setfill('0') << offsetHours
           << ':' << std::setw(2) << std::setfill('0') << offsetMinutes;
    return output.str();
}

std::string cleanField(std::string_view value) {
    std::string result;
    result.reserve(value.size());
    for (const char character : value) {
        if (character == '\n') {
            result += "\\n";
        } else if (character == '\r') {
            result += "\\r";
        } else if (character == '\t') {
            result += "\\t";
        } else {
            result += character;
        }
    }
    return result;
}
}

void Logger::setLogFilePath(std::string_view utf8Path) noexcept {
    try {
        std::lock_guard lock(loggerMutex());
        std::u8string encodedPath;
        encodedPath.reserve(utf8Path.size());
        for (const unsigned char character : utf8Path) {
            encodedPath.push_back(static_cast<char8_t>(character));
        }
        loggerPath() = fs::path(encodedPath);
        const fs::path parent = loggerPath().parent_path();
        if (!parent.empty()) {
            std::error_code error;
            fs::create_directories(parent, error);
        }
    } catch (...) {
        // Logging must never interrupt the application.
    }
}

void Logger::info(std::string_view category, std::string_view message) noexcept {
    write("INFO", category, message);
}

void Logger::warning(std::string_view category, std::string_view message) noexcept {
    write("WARNING", category, message);
}

void Logger::error(std::string_view category, std::string_view message) noexcept {
    write("ERROR", category, message);
}

void Logger::write(std::string_view level, std::string_view category,
                   std::string_view message) noexcept {
    try {
        std::lock_guard lock(loggerMutex());
        const fs::path parent = loggerPath().parent_path();
        if (!parent.empty()) {
            std::error_code error;
            fs::create_directories(parent, error);
            if (error) {
                std::clog << "Не удалось создать каталог журнала: " << error.message() << '\n';
                return;
            }
        }

        std::ofstream output(loggerPath(), std::ios::app);
        if (!output) {
            std::clog << "Не удалось открыть файл журнала для записи.\n";
            return;
        }
        output << '[' << timestamp() << "] [" << cleanField(level) << "] ["
               << cleanField(category) << "] " << cleanField(message) << '\n';
        output.flush();
    } catch (...) {
        // Logging must never interrupt the application, including during exception handling.
    }
}
