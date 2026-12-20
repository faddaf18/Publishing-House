#pragma once
#include <compare>
#include <iosfwd>
#include <memory>
#include <string>

class Author {
    int id_ = 0;
    std::string lastName_;               
    std::string firstName_;          
    std::string middleName_;                                  
    std::string email_;
    std::string phone_;
public:
    Author() = default;
    Author(int id, std::string lastName, std::string firstName, std::string middleName,
           std::string email, const std::string& phone);

    int getId() const { return id_; }
    const std::string& getLastName() const { return lastName_; }
    const std::string& getFirstName() const { return firstName_; }
    const std::string& getMiddleName() const { return middleName_; }
    std::string getFullName() const;                            
    const std::string& getEmail() const { return email_; }
    const std::string& getPhone() const { return phone_; }

    void setName(const std::string& lastName, const std::string& firstName,
                 const std::string& middleName);
    void setContacts(const std::string& email, const std::string& phone);

    friend bool operator==(const Author& left, const Author& right) {
        return left.id_ == right.id_ && left.lastName_ == right.lastName_ &&
               left.firstName_ == right.firstName_ && left.middleName_ == right.middleName_;
    }
    friend std::strong_ordering operator<=>(const Author& left, const Author& right) {
        if (auto comparison = left.lastName_ <=> right.lastName_; comparison != 0) return comparison;
        if (auto comparison = left.firstName_ <=> right.firstName_; comparison != 0) return comparison;
        if (auto comparison = left.middleName_ <=> right.middleName_; comparison != 0) return comparison;
        return left.id_ <=> right.id_;
    }

    friend std::ostream& operator<<(std::ostream& os, const Author& a) { return Author::writeRecord(os, a); }
    friend std::istream& operator>>(std::istream& is, Author& a) { return Author::readRecord(is, a); }

private:
    static std::ostream& writeRecord(std::ostream& os, const Author& a);
    static std::istream& readRecord(std::istream& is, Author& a);
};

using AuthorPtr = std::shared_ptr<Author>;
