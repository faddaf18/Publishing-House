#pragma once
                                                                              
#include <stdexcept>
#include <utility>
#include <string>
#include <format>

class PublishingException : public std::runtime_error {
private:
    std::string message_;

public:
    explicit PublishingException(std::string message)
        : std::runtime_error(message), message_(std::move(message)) {}
    const char* what() const noexcept override { return message_.c_str(); }
};

class FileCorruptedException : public PublishingException {
    std::string fileName_;
public:
    explicit FileCorruptedException(std::string fileName)
        : PublishingException(std::format("Файл повреждён или имеет неверный формат: {}", fileName)),
          fileName_(std::move(fileName)) {}
    const std::string& fileName() const { return fileName_; }
};

class InvalidInputException : public PublishingException {
    std::string fieldName_;
public:
    explicit InvalidInputException(std::string fieldName)
        : PublishingException(std::format("Некорректное значение поля: {}", fieldName)),
          fieldName_(std::move(fieldName)) {}
    const std::string& fieldName() const { return fieldName_; }
};

class ObjectNotFoundException : public PublishingException {
    int objectId_;
public:
    explicit ObjectNotFoundException(int objectId)
        : PublishingException(std::format("Объект с id = {} не найден", objectId)),
          objectId_(objectId) {}
    int objectId() const { return objectId_; }
};

class ContractExpiredException : public PublishingException {
    int contractId_;
public:
    explicit ContractExpiredException(int contractId)
        : PublishingException(std::format("Срок действия договора №{} истёк", contractId)),
          contractId_(contractId) {}
    int contractId() const { return contractId_; }
};
