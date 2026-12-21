#include "core/headers/PrintBook.h"
#include <utility>
#include <istream>
#include <ostream>
#include "core/headers/EnumUtils.h"
#include "core/headers/exceptions/InvalidInputException.h"

PrintBook::PrintBook(PrintBookData data)
    : Publication(data.id, std::move(data.title), std::move(data.genre), data.year, data.authorId),
      pageCount_(data.pageCount), coverType_(data.coverType), printRun_(data.printRun) {}

void PrintBook::setPrintRun(int printRun) {
    if (printRun <= 0) throw InvalidInputException("тираж");
    printRun_ = printRun;
}

                                                                                   
double PrintBook::calculateCost() const {
    const double fixedCosts = 500.0;
    double unit = 1.5 + pageCount_ * 0.015 + (coverType_ == CoverType::Hard ? 3.0 : 0.8);
    return fixedCosts + unit * printRun_;
}

int PrintBook::productionDays() const {
    return 14 + printRun_ / 500 + (coverType_ == CoverType::Hard ? 5 : 0);
}

void PrintBook::write(std::ostream& os) const {
    os << pageCount_ << ' ' << util::toUnderlying(coverType_) << ' ' << printRun_;
}

void PrintBook::read(std::istream& is) {
    int cover = 0;
    is >> pageCount_ >> cover >> printRun_;
    if (cover != 0 && cover != 1) is.setstate(std::ios::failbit);
    coverType_ = static_cast<CoverType>(cover);
}
