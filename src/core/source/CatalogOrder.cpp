#include <utility>
#include "core/headers/CatalogOrder.h"
#include <iomanip>
#include <istream>
#include <ostream>
#include "core/headers/EnumUtils.h"

                                                                                 
std::ostream& CatalogOrder::writeRecord(std::ostream& os, const CatalogOrder& o) {
    return os << o.id_ << ' ' << o.publicationId_ << ' ' << std::quoted(o.customer_) << ' ' << o.quantity_ << ' '
              << o.unitPrice_ << ' ' << std::quoted(o.date_) << ' ' << util::toUnderlying(o.status_) << ' '
              << o.employeeId_;
}

std::istream& CatalogOrder::readRecord(std::istream& is, CatalogOrder& o) {
    int id;
    int pub;
    int quantity;
    int status;
    int employee;
    double price;
    std::string customer;
    std::string date;
    if (!(is >> id >> pub >> std::quoted(customer) >> quantity >> price >> std::quoted(date) >> status >> employee))
        return is;
    if (quantity <= 0 || price < 0 || status < 0 || status > 3) {
        is.setstate(std::ios::failbit);
        return is;
    }
    o = CatalogOrder(id, pub, customer, quantity, price, date, employee);
    o.status_ = static_cast<OrderStatus>(status);
    return is;
}
