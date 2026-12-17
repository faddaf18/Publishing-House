                                                                                                       
#include <algorithm>
#include <array>
#include <utility>
#include "Exceptions.h"
#include "PublishingHouse.h"
#include "Utils.h"

namespace {
bool isPngData(const std::string& s) {
    static constexpr std::array<unsigned char, 8> signature{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    if (s.size() < 8) return false;
    for (int i = 0; i < 8; ++i)
        if (static_cast<unsigned char>(s[i]) != signature[static_cast<std::size_t>(i)]) return false;
    return true;
}
}

                                                                          
StockInfo PublishingHouse::stockInfo(int publicationId) const {
    StockInfo info;
    for (const auto& r : printRequests_) {
        if (r->getPublicationId() != publicationId) continue;
        if (r->getStatus() == PrintStatus::Ready) {
            info.printed += r->getCopies();
            info.inTransit += r->getCopies();
        } else if (r->getStatus() == PrintStatus::Delivered) {
            info.printed += r->getCopies();
            info.received += r->getCopies();
        }
    }
    for (const auto& o : catalogOrders_) {
        if (o->getPublicationId() != publicationId) continue;
        if (o->getStatus() == OrderStatus::New || o->getStatus() == OrderStatus::Paid) info.reserved += o->getQuantity();
        else if (o->getStatus() == OrderStatus::Shipped) info.shipped += o->getQuantity();
    }
    return info;
}

bool PublishingHouse::inCatalog(int publicationId) const {
    if (stockInfo(publicationId).printed > 0) return true;
    for (const auto& o : catalogOrders_)
        if (o->getPublicationId() == publicationId) return true;
    return false;
}

std::vector<int> PublishingHouse::catalogPublicationIds() const {
    std::vector<std::pair<std::string, int>> found;                                      
    for (const auto& p : publications_)
        if (inCatalog(p->getId())) found.emplace_back(util::toLowerUtf8(p->getTitle()), p->getId());
    std::sort(found.begin(), found.end());
    std::vector<int> ids;
    for (const auto& f : found) ids.push_back(f.second);
    return ids;
}

CatalogItem PublishingHouse::catalogItem(int publicationId) const {
    publications_.findById(publicationId);
    try {
        return *catalogItems_.findById(publicationId);
    } catch (const ObjectNotFoundException&) {
        return CatalogItem(publicationId, 20.0, 50, "");                                                    
    }
}

void PublishingHouse::updateCatalogItem(int publicationId, double price, int minStock,
                                        const std::string& annotation) {
    publications_.findById(publicationId);
    if (price < 0.01 || price > 100000.0) throw InvalidInputException("цена (от 0,01 до 100 000 BYN)");
    if (minStock < 0 || minStock > 1000000) throw InvalidInputException("порог остатка");
    for (unsigned char c : annotation)
        if (c < 0x20 || c == 0x7F) throw InvalidInputException("аннотация (недопустимые символы)");
    if (annotation.size() > 1200) throw InvalidInputException("аннотация (слишком длинная)");

    try {
        catalogItems_.findById(publicationId)->setData(price, minStock, annotation);
    } catch (const ObjectNotFoundException&) {
        catalogItems_.add(std::make_shared<CatalogItem>(publicationId, price, minStock, annotation));
    }
}

void PublishingHouse::setCatalogCover(int publicationId, std::string png) {
    publications_.findById(publicationId);
    if (!png.empty() && !isPngData(png)) throw InvalidInputException("обложка (ожидается изображение PNG)");
    if (png.size() > 3 * 1024 * 1024) throw InvalidInputException("обложка (файл больше 3 МБ)");
    CatalogItemPtr item;
    try {
        item = catalogItems_.findById(publicationId);
    } catch (const ObjectNotFoundException&) {
        item = std::make_shared<CatalogItem>(catalogItem(publicationId));
        catalogItems_.add(item);
    }
    item->setCover(std::move(png));
}

CatalogOrder& PublishingHouse::createOrder(int publicationId, const std::string& customer, int quantity,
                                           int employeeId, const std::string& today) {
    publications_.findById(publicationId);
    if (!inCatalog(publicationId)) throw PublishingException("Издание ещё не напечатано: его нет в каталоге");
    if (employeeId != 0) employees_.findById(employeeId);
    if (customer.size() < 3 || !util::isValidTitle(customer, 120)) throw InvalidInputException("покупатель (не короче 2 символов)");
    if (quantity < 1) throw InvalidInputException("количество");
    const long long available = stockInfo(publicationId).available();
    if (quantity > available)
        throw PublishingException("На складе доступно только " + std::to_string(available < 0 ? 0 : available) +
                                  " экз., а в заказе " + std::to_string(quantity));

    const double price = catalogItem(publicationId).getPrice();                                       
    auto order = std::make_shared<CatalogOrder>(catalogOrders_.nextId(), publicationId, customer, quantity,
                                                price, today, employeeId);
    catalogOrders_.add(order);
    return *order;
}

void PublishingHouse::changeOrderStatus(int orderId, OrderStatus next) {
    auto order = catalogOrders_.findById(orderId);
    const auto allowed = allowedNext(order->getStatus());
    if (std::find(allowed.begin(), allowed.end(), next) == allowed.end())
        throw PublishingException(std::string("Недопустимый переход статуса заказа: «") + toString(order->getStatus()) +
                                  "» → «" + toString(next) + "»");
    order->setStatus(next);                                                                   
}

void PublishingHouse::removeOrder(int orderId) { catalogOrders_.removeById(orderId); }

std::vector<CatalogOrderPtr> PublishingHouse::ordersOf(int publicationId) const {
    return catalogOrders_.findIf([publicationId](const CatalogOrder& o) { return o.getPublicationId() == publicationId; });
}
