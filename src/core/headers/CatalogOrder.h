#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

                                                                                    
enum class OrderStatus { New, Paid, Shipped, Cancelled };

inline const char* toString(OrderStatus s) {
    using enum OrderStatus;
    switch (s) {
        case New:       return "Новый";
        case Paid:      return "Оплачен";
        case Shipped:   return "Выдан покупателю";
        case Cancelled: return "Отменён";
    }
    return "?";
}

inline std::vector<OrderStatus> allowedNext(OrderStatus s) {
    using enum OrderStatus;
    switch (s) {
        case New:  return {Paid, Cancelled};
        case Paid: return {Shipped, Cancelled};
        default:                return {};
    }
}

class CatalogOrder {
    int id_ = 0;
    int publicationId_ = 0;
    std::string customer_;
    int quantity_ = 0;
    double unitPrice_ = 0;                                          
    std::string date_;                        
    OrderStatus status_ = OrderStatus::New;
    int employeeId_ = 0;                                       
public:
    CatalogOrder() = default;
    CatalogOrder(int id, int publicationId, std::string customer, int quantity, double unitPrice,
                 std::string date, int employeeId)
        : id_(id), publicationId_(publicationId), customer_(std::move(customer)), quantity_(quantity),
          unitPrice_(unitPrice), date_(std::move(date)), employeeId_(employeeId) {}

    int getId() const { return id_; }
    int getPublicationId() const { return publicationId_; }
    const std::string& getCustomer() const { return customer_; }
    int getQuantity() const { return quantity_; }
    double getUnitPrice() const { return unitPrice_; }
    const std::string& getDate() const { return date_; }
    OrderStatus getStatus() const { return status_; }
    int getEmployeeId() const { return employeeId_; }
    double total() const { return quantity_ * unitPrice_; }

    void setStatus(OrderStatus s) { status_ = s; }

    friend bool operator==(const CatalogOrder& left, const CatalogOrder& right) { return left.id_ == right.id_; }

    friend std::ostream& operator<<(std::ostream& os, const CatalogOrder& o) { return CatalogOrder::writeRecord(os, o); }
    friend std::istream& operator>>(std::istream& is, CatalogOrder& o) { return CatalogOrder::readRecord(is, o); }

private:
    static std::ostream& writeRecord(std::ostream& os, const CatalogOrder& o);
    static std::istream& readRecord(std::istream& is, CatalogOrder& o);
};

using CatalogOrderPtr = std::shared_ptr<CatalogOrder>;
