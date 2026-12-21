#pragma once
#include <compare>
#include <iosfwd>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include "core/headers/Author.h"
#include "core/headers/Publication.h"

enum class ContractStatus { Draft, Signed, Active, Expired, Terminated };

inline const char* toString(ContractStatus s) {
    using enum ContractStatus;
    switch (s) {
        case Draft:      return "Черновик";
        case Signed:     return "Подписан";
        case Active:     return "Действует";
        case Expired:    return "Истёк";
        case Terminated: return "Расторгнут";
    }
    return "?";
}

                                                                                
class Contract {
    int id_;
    Author* author_;
    Publication* publication_;
    double royaltyPercent_;
    std::string signDate_;
    std::string expiryDate_;
    ContractStatus status_ = ContractStatus::Draft;
    int employeeId_ = 0;                                                                 
    std::string authorSignature_;                                                               
    std::string employeeSignature_;                                       
public:
    Contract(int id, Author* author, Publication* publication,
             double royaltyPercent, std::string signDate, std::string expiryDate);

    int getId() const { return id_; }
    Author* getAuthor() const { return author_; }
    Publication* getPublication() const { return publication_; }
    double getRoyaltyPercent() const { return royaltyPercent_; }
    const std::string& getSignDate() const { return signDate_; }
    const std::string& getExpiryDate() const { return expiryDate_; }
    ContractStatus getStatus() const { return status_; }
    void setStatus(ContractStatus status) { status_ = status; }

    int getEmployeeId() const { return employeeId_; }
    void setEmployeeId(int employeeId) { employeeId_ = employeeId; }

    const std::string& getAuthorSignature() const { return authorSignature_; }
    const std::string& getEmployeeSignature() const { return employeeSignature_; }
    bool hasAuthorSignature() const { return !authorSignature_.empty(); }
    bool hasEmployeeSignature() const { return !employeeSignature_.empty(); }
    void setSignatures(std::string authorPng, std::string employeePng) {
        authorSignature_ = std::move(authorPng);
        employeeSignature_ = std::move(employeePng);
    }

                                                          
    void setTerms(Author* author, Publication* publication, double royaltyPercent,
                  std::string signDate, std::string expiryDate) {
        author_ = author;
        publication_ = publication;
        royaltyPercent_ = royaltyPercent;
        signDate_ = std::move(signDate);
        expiryDate_ = std::move(expiryDate);
    }

                                                     
    double calculateRoyalty(double revenue) const { return revenue * royaltyPercent_ / 100.0; }
    bool isExpired(std::string_view today) const { return expiryDate_ < today; }

    friend bool operator==(const Contract& left, const Contract& right) { return left.id_ == right.id_; }
    friend std::strong_ordering operator<=>(const Contract& left, const Contract& right) { return left.id_ <=> right.id_; }

    friend std::ostream& operator<<(std::ostream& os, const Contract& c) { return Contract::writeRecord(os, c); }

private:
    static std::ostream& writeRecord(std::ostream& os, const Contract& c);
};

using ContractPtr = std::shared_ptr<Contract>;
