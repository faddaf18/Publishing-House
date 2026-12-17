#include "Genre.h"
#include <iomanip>
#include <istream>
#include <ostream>

                        
std::ostream& operator<<(std::ostream& os, const Genre& g) {
    return os << g.id_ << ' ' << std::quoted(g.name_);
}

std::istream& operator>>(std::istream& is, Genre& g) {
    int id;
    std::string name;
    if (is >> id >> std::quoted(name)) g = Genre(id, name);
    return is;
}
