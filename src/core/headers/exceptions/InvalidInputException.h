#pragma once

#include "PublishingException.h"
#include <format>
#include <string>
#include <utility>

class InvalidInputException : public PublishingException {
    std::string fieldName_;
public:
    explicit InvalidInputException(std::string fieldName)
        : PublishingException(std::format("Некорректное значение поля: {}", fieldName),
                              "InvalidInputException"),
          fieldName_(std::move(fieldName)) {}
    const std::string& fieldName() const { return fieldName_; }
};
