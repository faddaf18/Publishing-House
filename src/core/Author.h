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
           std::string email, std::string phone);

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

    bool operator==(const Author& other) const;
    std::strong_ordering operator<=>(const Author& other) const;

    friend std::ostream& operator<<(std::ostream& os, const Author& a);
    friend std::istream& operator>>(std::istream& is, Author& a);
};

using AuthorPtr = std::shared_ptr<Author>;
