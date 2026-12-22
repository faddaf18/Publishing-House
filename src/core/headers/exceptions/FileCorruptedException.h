#pragma once

#include "PublishingException.h"
#include <format>
#include <string>
#include <utility>

class FileCorruptedException : public PublishingException {
    std::string fileName_;
public:
    explicit FileCorruptedException(std::string fileName)
        : PublishingException(std::format("Файл повреждён или имеет неверный формат: {}", fileName),
                              "FileCorruptedException"),
          fileName_(std::move(fileName)) {}
    const std::string& fileName() const { return fileName_; }
};
