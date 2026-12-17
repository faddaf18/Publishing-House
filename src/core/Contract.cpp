#include "Contract.h"
#include <utility>
#include <iomanip>
#include <ostream>

Contract::Contract(int id, Author* author, Publication* publication,
                   double royaltyPercent, std::string signDate, std::string expiryDate)
    : id_(id), author_(author), publication_(publication), royaltyPercent_(royaltyPercent),
      signDate_(std::move(signDate)), expiryDate_(std::move(expiryDate)) {}

// Формат: id authorId publicationId роялти "дата подписания" "дата окончания" статус employeeId
// (подписи хранятся отдельными PNG-файлами, см. FileStorage)
std::ostream& operator<<(std::ostream& os, const Contract& c) {
    return os << c.id_ << ' ' << c.author_->getId() << ' ' << c.publication_->getId() << ' '
              << c.royaltyPercent_ << ' ' << std::quoted(c.signDate_) << ' '
              << std::quoted(c.expiryDate_) << ' ' << static_cast<int>(c.status_) << ' '
              << c.employeeId_;
}
