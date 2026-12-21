#include "core/headers/EBook.h"
#include <utility>
#include <istream>
#include <ostream>
#include "core/headers/EnumUtils.h"

EBook::EBook(int id, std::string title, std::string genre, int year, int authorId,
             double fileSizeMb, EBookFormat format)
    : Publication(id, std::move(title), std::move(genre), year, authorId),
      fileSizeMb_(fileSizeMb), format_(format) {}

                                                                         
double EBook::calculateCost() const {
    double formatFee = 0.0;
    using enum EBookFormat;
    switch (format_) {
        case PDF:  formatFee = 0.0;  break;
        case EPUB: formatFee = 50.0; break;
        case FB2:  formatFee = 30.0; break;
    }
    return 150.0 + fileSizeMb_ * 20.0 + formatFee;
}

int EBook::productionDays() const {
    return 7 + static_cast<int>(fileSizeMb_ / 10.0);
}

void EBook::write(std::ostream& os) const {
    os << fileSizeMb_ << ' ' << util::toUnderlying(format_);
}

void EBook::read(std::istream& is) {
    int fmt = 0;
    is >> fileSizeMb_ >> fmt;
    if (fmt < 0 || fmt > 2) is.setstate(std::ios::failbit);
    format_ = static_cast<EBookFormat>(fmt);
}
