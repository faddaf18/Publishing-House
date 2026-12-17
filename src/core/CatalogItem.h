#pragma once
#include <iosfwd>
#include <memory>
#include <string>

// Карточка издания в каталоге: цена, порог остатка, аннотация и обложка.
// Остатки на складе считаются по заявкам на печать и заказам (см. PublishingHouse::stockInfo).
class CatalogItem {
    int publicationId_ = 0;
    double price_ = 20.0;        // розничная цена одного экземпляра, BYN
    int minStock_ = 50;          // ниже этого остатка каталог предупреждает «мало на складе»
    std::string annotation_;     // краткое описание книги
    std::string cover_;          // обложка: PNG-изображение (пусто — обложки нет, рисуется заставка)
public:
    CatalogItem() = default;
    CatalogItem(int publicationId, double price, int minStock, std::string annotation)
        : publicationId_(publicationId), price_(price), minStock_(minStock), annotation_(std::move(annotation)) {}

    int getId() const { return publicationId_; }   // идентификатор карточки = идентификатор издания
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

    bool operator==(const CatalogItem& other) const { return publicationId_ == other.publicationId_; }

    friend std::ostream& operator<<(std::ostream& os, const CatalogItem& c);
    friend std::istream& operator>>(std::istream& is, CatalogItem& c);
};

using CatalogItemPtr = std::shared_ptr<CatalogItem>;
