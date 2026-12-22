#include "core/headers/Logger.h"

#include <array>
#include <charconv>
#include <chrono>
#include <ctime>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <string_view>
#include <stdexcept>
#include <system_error>

namespace {
    namespace fs = std::filesystem;

    class LoggerTimestampException final : public std::runtime_error {
    public:
        using std::runtime_error::runtime_error;
    };

    std::mutex& loggerMutex() {
        static std::mutex mutex;
        return mutex;
    }

    fs::path& loggerPath() {
        static fs::path path = fs::path("logs") / "publishing_house.log";
        return path;
    }

    bool safeLocalTime(const std::time_t& value, std::tm& result) noexcept {
#if defined(_WIN32)
        return localtime_s(&result, &value) == 0;
#else
        return localtime_r(&value, &result) != nullptr;
#endif
    }

    bool safeUtcTime(const std::time_t& value, std::tm& result) noexcept {
#if defined(_WIN32)
        return gmtime_s(&result, &value) == 0;
#else
        return gmtime_r(&value, &result) != nullptr;
#endif
    }

    std::chrono::seconds timezoneOffsetSeconds(const std::tm& localTime,
        const std::tm& utcTime) noexcept {
        using namespace std::chrono;

        const year_month_day localDate{
            year{ localTime.tm_year + 1900 },
            month{ static_cast<unsigned>(localTime.tm_mon + 1) },
            day{ static_cast<unsigned>(localTime.tm_mday) }
        };
        const year_month_day utcDate{
            year{ utcTime.tm_year + 1900 },
            month{ static_cast<unsigned>(utcTime.tm_mon + 1) },
            day{ static_cast<unsigned>(utcTime.tm_mday) }
        };

        const auto localDateTime = sys_days{ localDate } + hours{ localTime.tm_hour }
        + minutes{ localTime.tm_min } + seconds{ localTime.tm_sec };
        const auto utcDateTime = sys_days{ utcDate } + hours{ utcTime.tm_hour }
        + minutes{ utcTime.tm_min } + seconds{ utcTime.tm_sec };

        return duration_cast<seconds>(localDateTime - utcDateTime);
    }

    void appendPaddedNumber(std::string& output, int value, std::size_t width) {
        std::array<char, 32> buffer{};
        const auto conversion = std::to_chars(
            buffer.data(), buffer.data() + buffer.size(), value);
        if (conversion.ec != std::errc{}) {
            return;
        }

        if (const auto length = static_cast<std::size_t>(conversion.ptr - buffer.data());
            length < width) {
            output.append(width - length, '0');
        }
        output.append(buffer.data(),
            static_cast<std::size_t>(conversion.ptr - buffer.data()));
    }

    std::string timestamp() {
        using namespace std::chrono;

        const auto now = system_clock::now();
        const auto wholeSeconds = floor<seconds>(now);
        const std::time_t nowTime = system_clock::to_time_t(wholeSeconds);

        std::tm localTime{};
        std::tm utcTime{};
        if (!safeLocalTime(nowTime, localTime) || !safeUtcTime(nowTime, utcTime)) {
            throw LoggerTimestampException(
                "Не удалось определить локальное время для журнала.");
        }

        const auto offset = timezoneOffsetSeconds(localTime, utcTime).count();
        const auto absoluteOffset = offset < 0 ? -offset : offset;
        const auto offsetHours = static_cast<int>(absoluteOffset / 3600);
        const auto offsetMinutes = static_cast<int>((absoluteOffset % 3600) / 60);
        const auto millisecondPart = static_cast<int>(
            duration_cast<std::chrono::milliseconds>(now - wholeSeconds).count());

        std::string result;
        result.reserve(32);
        appendPaddedNumber(result, localTime.tm_year + 1900, 4);
        result += '-';
        appendPaddedNumber(result, localTime.tm_mon + 1, 2);
        result += '-';
        appendPaddedNumber(result, localTime.tm_mday, 2);
        result += ' ';
        appendPaddedNumber(result, localTime.tm_hour, 2);
        result += ':';
        appendPaddedNumber(result, localTime.tm_min, 2);
        result += ':';
        appendPaddedNumber(result, localTime.tm_sec, 2);
        result += '.';
        appendPaddedNumber(result, millisecondPart, 3);
        result += offset < 0 ? '-' : '+';
        appendPaddedNumber(result, offsetHours, 2);
        result += ':';
        appendPaddedNumber(result, offsetMinutes, 2);

        return result;
    }

    std::string cleanField(std::string_view value) {
        std::string result;
        result.reserve(value.size());
        for (const char character : value) {
            if (character == '\n') {
                result += "\\n";
            }
            else if (character == '\r') {
                result += "\\r";
            }
            else if (character == '\t') {
                result += "\\t";
            }
            else {
                result += character;
            }
        }
        return result;
    }

    void reportLoggerFailure(const std::exception& exception) noexcept {
        std::clog << "Ошибка журналирования: " << exception.what() << '\n';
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

        if (const fs::path parent = loggerPath().parent_path(); !parent.empty()) {
            std::error_code error;
            fs::create_directories(parent, error);
            if (error) {
                std::clog << "Не удалось создать каталог журнала: " << error.message() << '\n';
            }
        }
    }
    catch (const std::exception& exception) {
        reportLoggerFailure(exception);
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

        if (const fs::path parent = loggerPath().parent_path(); !parent.empty()) {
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
    }
    catch (const std::exception& exception) {
        reportLoggerFailure(exception);
    }
}
