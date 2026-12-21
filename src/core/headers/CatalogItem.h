#pragma once
#include <iosfwd>
#include <memory>
#include <string>

                                                                         
                                                                                               
class CatalogItem {
    int publicationId_ = 0;
    double price_ = 20.0;                                                
    int minStock_ = 50;                                                                      
    std::string annotation_;                              
    std::string cover_;                                                                              
public:
    CatalogItem() = default;
    CatalogItem(int publicationId, double price, int minStock, std::string annotation)
        : publicationId_(publicationId), price_(price), minStock_(minStock), annotation_(std::move(annotation)) {}

    int getId() const { return publicationId_; }                                                    
    int getPublicationId() const { return publicationId_; }
    double getPrice() const { return price_; }
    int getMinStock() const { return minStock_; }
    const std::string& getAnnotation() const { return annotation_; }
    const std::string& getCover() const { return cover_; }
    bool hasCover() const { return !cover_.empty(); }

    void setData(double price, int minStock, std::string annotation) {
        price_ = price;
        minStock_ = minStock;
        annotation_ = std::move(annotation);
    }
    void setCover(std::string png) { cover_ = std::move(png); }

    friend bool operator==(const CatalogItem& left, const CatalogItem& right) { return left.publicationId_ == right.publicationId_; }

    friend std::ostream& operator<<(std::ostream& os, const CatalogItem& c) { return CatalogItem::writeRecord(os, c); }
    friend std::istream& operator>>(std::istream& is, CatalogItem& c) { return CatalogItem::readRecord(is, c); }

private:
    static std::ostream& writeRecord(std::ostream& os, const CatalogItem& c);
    static std::istream& readRecord(std::istream& is, CatalogItem& c);
};

using CatalogItemPtr = std::shared_ptr<CatalogItem>;
