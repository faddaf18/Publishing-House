#pragma once
#include <iosfwd>
#include <memory>
#include <string>

                                           
class PrintShop {
    int id_ = 0;
    std::string name_, city_, address_;
    double pricePerPage_ = 0;                                       
    double setupFee_ = 0;                                             
public:
    PrintShop() = default;
    PrintShop(int id, std::string name, std::string city, std::string address, double pricePerPage,
              double setupFee)
        : id_(id), name_(std::move(name)), city_(std::move(city)), address_(std::move(address)),
          pricePerPage_(pricePerPage), setupFee_(setupFee) {}

    int getId() const { return id_; }
    const std::string& getName() const { return name_; }
    const std::string& getCity() const { return city_; }
    const std::string& getAddress() const { return address_; }
    double getPricePerPage() const { return pricePerPage_; }
    double getSetupFee() const { return setupFee_; }

    bool operator==(const PrintShop& other) const { return id_ == other.id_; }

    friend std::ostream& operator<<(std::ostream& os, const PrintShop& s);
    friend std::istream& operator>>(std::istream& is, PrintShop& s);
};

using PrintShopPtr = std::shared_ptr<PrintShop>;
