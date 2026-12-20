#include "PrintShop.h"
#include <iomanip>
#include <istream>
#include <ostream>

                                                                  
std::ostream& operator<<(std::ostream& os, const PrintShop& s) {
    return os << s.id_ << ' ' << std::quoted(s.name_) << ' ' << std::quoted(s.city_) << ' '
              << std::quoted(s.address_) << ' ' << s.pricePerPage_ << ' ' << s.setupFee_;
}

std::istream& operator>>(std::istream& is, PrintShop& s) {
    int id;
    std::string name;
    std::string city;
    std::string address;
    double price;
    double setup;
    if (is >> id >> std::quoted(name) >> std::quoted(city) >> std::quoted(address) >> price >> setup)
        s = PrintShop(id, name, city, address, price, setup);
    return is;
}
