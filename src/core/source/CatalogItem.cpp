#include "core/headers/CatalogItem.h"
#include <iomanip>
#include <istream>
#include <ostream>

                                                                                       
std::ostream& CatalogItem::writeRecord(std::ostream& os, const CatalogItem& c) {
    return os << c.publicationId_ << ' ' << c.price_ << ' ' << c.minStock_ << ' ' << std::quoted(c.annotation_);
}

std::istream& CatalogItem::readRecord(std::istream& is, CatalogItem& c) {
    int id;
    int minStock;
    double price;
    if (std::string annotation; is >> id >> price >> minStock >> std::quoted(annotation)) {
        if (price <= 0 || minStock < 0) {
            is.setstate(std::ios::failbit);
            return is;
        }
        c = CatalogItem(id, price, minStock, annotation);
    }
    return is;
}
