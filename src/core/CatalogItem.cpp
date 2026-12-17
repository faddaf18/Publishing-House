#include "CatalogItem.h"
#include <iomanip>
#include <istream>
#include <ostream>

// Формат: publicationId цена порог "аннотация" (обложка хранится отдельным PNG-файлом)
std::ostream& operator<<(std::ostream& os, const CatalogItem& c) {
    return os << c.publicationId_ << ' ' << c.price_ << ' ' << c.minStock_ << ' ' << std::quoted(c.annotation_);
}

std::istream& operator>>(std::istream& is, CatalogItem& c) {
    int id, minStock;
    double price;
    std::string annotation;
    if (is >> id >> price >> minStock >> std::quoted(annotation)) {
        if (price <= 0 || minStock < 0) {
            is.setstate(std::ios::failbit);
            return is;
        }
        c = CatalogItem(id, price, minStock, annotation);
    }
    return is;
}
