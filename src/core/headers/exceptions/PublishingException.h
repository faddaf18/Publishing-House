#pragma once

#include <stdexcept>
#include <string>
#include <utility>

class PublishingException : public std::runtime_error {
private:
    std::string message_;

public:
    explicit PublishingException(std::string message)
        : std::runtime_error(message), message_(std::move(message)) {}

    const char* what() const noexcept override { return message_.c_str(); }
};
