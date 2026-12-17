#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

                                                                                    
enum class OrderStatus { New, Paid, Shipped, Cancelled };

inline const char* toString(OrderStatus s) {
    switch (s) {
        case OrderStatus::New:       return "Новый";
        case OrderStatus::Paid:      return "Оплачен";
        case OrderStatus::Shipped:   return "Выдан покупателю";
        case OrderStatus::Cancelled: return "Отменён";
    }
    return "?";
}

inline std::vector<OrderStatus> allowedNext(OrderStatus s) {
    switch (s) {
        case OrderStatus::New:  return {OrderStatus::Paid, OrderStatus::Cancelled};
        case OrderStatus::Paid: return {OrderStatus::Shipped, OrderStatus::Cancelled};
        default:                return {};
    }
}

class CatalogOrder {
    int id_ = 0, publicationId_ = 0;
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

    bool operator==(const CatalogOrder& other) const { return id_ == other.id_; }

    friend std::ostream& operator<<(std::ostream& os, const CatalogOrder& o);
    friend std::istream& operator>>(std::istream& is, CatalogOrder& o);
};

using CatalogOrderPtr = std::shared_ptr<CatalogOrder>;
