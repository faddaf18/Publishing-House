#include "core/headers/Employee.h"
#include <iomanip>
#include <istream>
#include <ostream>
#include <utility>
#include "core/headers/Utils.h"

Employee::Employee(int id, std::string login, std::string fullName, std::string position,
                   std::string passwordHash)
    : id_(id), login_(std::move(login)), fullName_(std::move(fullName)),
      position_(std::move(position)), passwordHash_(std::move(passwordHash)) {}

bool Employee::checkPassword(std::string_view password) const {
    return util::hashPassword(login_, password) == passwordHash_;
}

                                             
std::ostream& Employee::writeRecord(std::ostream& os, const Employee& e) {
    return os << e.id_ << ' ' << std::quoted(e.login_) << ' ' << std::quoted(e.fullName_) << ' '
              << std::quoted(e.position_) << ' ' << std::quoted(e.passwordHash_);
}

std::istream& Employee::readRecord(std::istream& is, Employee& e) {
    int id;
    std::string login;
    std::string fullName;
    std::string position;
    if (std::string hash; is >> id >> std::quoted(login) >> std::quoted(fullName) >> std::quoted(position) >>
        std::quoted(hash))
        e = Employee(id, login, fullName, position, hash);
    return is;
}
