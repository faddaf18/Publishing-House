#include "core/headers/Genre.h"
#include <iomanip>
#include <istream>
#include <ostream>

                        
std::ostream& Genre::writeRecord(std::ostream& os, const Genre& g) {
    return os << g.id_ << ' ' << std::quoted(g.name_);
}

std::istream& Genre::readRecord(std::istream& is, Genre& g) {
    int id;
    if (std::string name; is >> id >> std::quoted(name)) g = Genre(id, name);
    return is;
}
