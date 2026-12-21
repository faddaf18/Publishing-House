#include "core/headers/Publication.h"
#include <utility>
#include <iomanip>
#include <istream>
#include <ostream>
#include "core/headers/exceptions/InvalidInputException.h"

Publication::Publication(int id, std::string title, std::string genre, int year, int authorId)
    : id_(id), title_(std::move(title)), genre_(std::move(genre)), year_(year), authorId_(authorId) {}

void Publication::setTitle(std::string_view title) {
    if (title.empty()) throw InvalidInputException("название");
    title_.assign(title);
}

void Publication::setGenre(std::string_view genre) {
    if (genre.empty()) throw InvalidInputException("жанр");
    genre_.assign(genre);
}

void Publication::setYear(int year) {
    if (year < 1450 || year > 2100) throw InvalidInputException("год издания");
    year_ = year;
}

                                                                         
std::ostream& Publication::writeRecord(std::ostream& os, const Publication& p) {
    os << p.typeName() << ' ' << p.id_ << ' ' << std::quoted(p.title_) << ' '
       << std::quoted(p.genre_) << ' ' << p.year_ << ' ' << p.authorId_ << ' ';
    p.write(os);
    return os;
}

std::istream& Publication::readRecord(std::istream& is, Publication& p) {
    std::string tag;
    is >> tag;
    if (tag != p.typeName()) {
        is.setstate(std::ios::failbit);
        return is;
    }
    is >> p.id_ >> std::quoted(p.title_) >> std::quoted(p.genre_) >> p.year_ >> p.authorId_;
    if (is) p.read(is);
    return is;
}
