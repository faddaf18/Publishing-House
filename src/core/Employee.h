#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include <string_view>

                                                                
class Employee {
    int id_ = 0;
    std::string login_;
    std::string fullName_;
    std::string position_;
    std::string passwordHash_;                                                
public:
    Employee() = default;
    Employee(int id, std::string login, std::string fullName, std::string position,
             std::string passwordHash);

    int getId() const { return id_; }
    const std::string& getLogin() const { return login_; }
    const std::string& getFullName() const { return fullName_; }
    const std::string& getPosition() const { return position_; }
    void setPosition(std::string_view position) { position_.assign(position); }

    bool checkPassword(std::string_view password) const;

    friend bool operator==(const Employee& left, const Employee& right) { return left.id_ == right.id_; }

    friend std::ostream& operator<<(std::ostream& os, const Employee& e) { return Employee::writeRecord(os, e); }
    friend std::istream& operator>>(std::istream& is, Employee& e) { return Employee::readRecord(is, e); }

private:
    static std::ostream& writeRecord(std::ostream& os, const Employee& e);
    static std::istream& readRecord(std::istream& is, Employee& e);
};

using EmployeePtr = std::shared_ptr<Employee>;
