#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include "core/headers/Logger.h"

class PublishingException : public std::runtime_error {
private:
    std::string message_;

public:
    explicit PublishingException(std::string message,
                                 std::string_view exceptionType = "PublishingException")
        : std::runtime_error(message), message_(std::move(message)) {
        try {
            const std::string logMessage = std::string(exceptionType) + ": " + message_;
            Logger::error("EXCEPTION", logMessage);
        } catch (...) {
            // Не допускаем повторного исключения во время регистрации исходного исключения.
        }
    }

    const char* what() const noexcept override { return message_.c_str(); }
};
