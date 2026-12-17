#include "PrintBook.h"
#include <utility>
#include <istream>
#include <ostream>
#include "Exceptions.h"

PrintBook::PrintBook(int id, std::string title, std::string genre, int year, int authorId,
                     int pageCount, CoverType coverType, int printRun)
    : Publication(id, std::move(title), std::move(genre), year, authorId),
      pageCount_(pageCount), coverType_(coverType), printRun_(printRun) {}

void PrintBook::setPrintRun(int printRun) {
    if (printRun <= 0) throw InvalidInputException("тираж");
    printRun_ = printRun;
}

// Условная формула: постоянные расходы + стоимость одного экземпляра * тираж (BYN)
double PrintBook::calculateCost() const {
    const double fixedCosts = 500.0;
    double unit = 1.5 + pageCount_ * 0.015 + (coverType_ == CoverType::Hard ? 3.0 : 0.8);
    return fixedCosts + unit * printRun_;
}

int PrintBook::productionDays() const {
    return 14 + printRun_ / 500 + (coverType_ == CoverType::Hard ? 5 : 0);
}

void PrintBook::write(std::ostream& os) const {
    os << pageCount_ << ' ' << static_cast<int>(coverType_) << ' ' << printRun_;
}

void PrintBook::read(std::istream& is) {
    int cover = 0;
    is >> pageCount_ >> cover >> printRun_;
    if (cover != 0 && cover != 1) is.setstate(std::ios::failbit);
    coverType_ = static_cast<CoverType>(cover);
}
