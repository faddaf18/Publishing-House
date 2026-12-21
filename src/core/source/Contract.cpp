#include "core/headers/Contract.h"
#include <utility>
#include <iomanip>
#include <ostream>
#include "core/headers/EnumUtils.h"

Contract::Contract(int id, Author* author, Publication* publication,
                   double royaltyPercent, std::string signDate, std::string expiryDate)
    : id_(id), author_(author), publication_(publication), royaltyPercent_(royaltyPercent),
      signDate_(std::move(signDate)), expiryDate_(std::move(expiryDate)) {}

                                                                                                
                                                             
std::ostream& Contract::writeRecord(std::ostream& os, const Contract& c) {
    return os << c.id_ << ' ' << c.author_->getId() << ' ' << c.publication_->getId() << ' '
              << c.royaltyPercent_ << ' ' << std::quoted(c.signDate_) << ' '
              << std::quoted(c.expiryDate_) << ' ' << util::toUnderlying(c.status_) << ' '
              << c.employeeId_;
}
