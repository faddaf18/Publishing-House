#pragma once
#include <iosfwd>
#include <memory>
#include <string>

                                                                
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
    void setPosition(const std::string& position) { position_ = position; }

    bool checkPassword(const std::string& password) const;

    bool operator==(const Employee& other) const { return id_ == other.id_; }

    friend std::ostream& operator<<(std::ostream& os, const Employee& e);
    friend std::istream& operator>>(std::istream& is, Employee& e);
};

using EmployeePtr = std::shared_ptr<Employee>;
