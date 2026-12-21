#include "core/headers/Author.h"
#include <utility>
#include <format>
#include <iomanip>
#include <istream>
#include <ostream>
#include "core/headers/Utils.h"
#include "core/headers/exceptions/InvalidInputException.h"

Author::Author(int id, std::string lastName, std::string firstName, std::string middleName,
               std::string email, const std::string& phone)
    : id_(id), lastName_(std::move(lastName)), firstName_(std::move(firstName)),
      middleName_(std::move(middleName)), email_(std::move(email)),
      phone_(util::formatPhone(phone)) {}                                                       

std::string Author::getFullName() const {
    std::string full = std::format("{} {}", lastName_, firstName_);
    if (!middleName_.empty()) full = std::format("{} {}", full, middleName_);
    return full;
}

void Author::setName(const std::string& lastName, const std::string& firstName,
                     const std::string& middleName) {
    if (!util::isValidName(lastName)) throw InvalidInputException("Фамилия");
    if (!util::isValidName(firstName)) throw InvalidInputException("Имя");
    if (!middleName.empty() && !util::isValidName(middleName))
        throw InvalidInputException("Отчество");
    lastName_ = lastName;
    firstName_ = firstName;
    middleName_ = middleName;
}

void Author::setContacts(const std::string& email, const std::string& phone) {
    if (!email.empty() && !util::isValidEmail(email)) throw InvalidInputException("Email");
    if (!phone.empty() && !util::isValidPhone(phone))
        throw InvalidInputException("Телефон (белорусский номер, например +375 29 123-45-67)");
    email_ = email;
    phone_ = phone.empty() ? std::string() : util::normalizePhone(phone);
}

std::ostream& Author::writeRecord(std::ostream& os, const Author& a) {
    return os << a.id_ << ' ' << std::quoted(a.lastName_) << ' ' << std::quoted(a.firstName_)
              << ' ' << std::quoted(a.middleName_) << ' ' << std::quoted(a.email_) << ' '
              << std::quoted(a.phone_);
}

std::istream& Author::readRecord(std::istream& is, Author& a) {
    int id;
    std::string last;
    std::string first;
    std::string middle;
    std::string email;
    if (std::string phone; is >> id >> std::quoted(last) >> std::quoted(first) >> std::quoted(middle) >>
        std::quoted(email) >> std::quoted(phone))
        a = Author(id, last, first, middle, email, phone);
    return is;
}
