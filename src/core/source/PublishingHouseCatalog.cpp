                                                                                                       
#include <algorithm>
#include <format>
#include <array>
#include <utility>
#include "core/headers/PublishingHouse.h"
#include "core/headers/Utils.h"
#include "core/headers/Logger.h"
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/InvalidInputException.h"

namespace {
bool isPngData(const std::string& s) {
    static constexpr std::array<unsigned char, 8> signature{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    if (s.size() < 8) return false;
    for (int i = 0; i < 8; ++i)
        if (static_cast<unsigned char>(s[i]) != signature[static_cast<std::size_t>(i)]) return false;
    return true;
}
}

                                                                          
StockInfo PublishingHouseCatalog::stockInfo(int publicationId) const {
    StockInfo info;
    for (const auto& r : repositories().printRequests) {
        if (r->getPublicationId() != publicationId) continue;
        if (r->getStatus() == PrintStatus::Ready) {
            info.printed += r->getCopies();
            info.inTransit += r->getCopies();
        } else if (r->getStatus() == PrintStatus::Delivered) {
            info.printed += r->getCopies();
            info.received += r->getCopies();
        }
    }
    for (const auto& o : repositories().catalogOrders) {
        using enum OrderStatus;
        if (o->getPublicationId() != publicationId) continue;
        if (o->getStatus() == New || o->getStatus() == Paid) info.reserved += o->getQuantity();
        else if (o->getStatus() == Shipped) info.shipped += o->getQuantity();
    }
    return info;
}

bool PublishingHouseCatalog::inCatalog(int publicationId) const {
    if (stockInfo(publicationId).printed > 0) return true;
    return std::ranges::any_of(repositories().catalogOrders, [publicationId](const auto& order) {
        return order->getPublicationId() == publicationId;
    });
}

std::vector<int> PublishingHouseCatalog::catalogPublicationIds() const {
    std::vector<std::pair<std::string, int>> found;                                      
    for (const auto& p : repositories().publications)
        if (inCatalog(p->getId())) found.emplace_back(util::toLowerUtf8(p->getTitle()), p->getId());
    std::ranges::sort(found);
    std::vector<int> ids;
    for (const auto& [title, publicationId] : found) {
        static_cast<void>(title);
        ids.push_back(publicationId);
    }
    return ids;
}

CatalogItem PublishingHouseCatalog::catalogItem(int publicationId) const {
    repositories().publications.findById(publicationId);
    if (repositories().catalogItems.containsId(publicationId)) {
        return *repositories().catalogItems.findById(publicationId);
    }
    return CatalogItem(publicationId, 20.0, 50, "");
}

void PublishingHouseCatalog::updateCatalogItem(int publicationId, double price, int minStock,
                                        const std::string& annotation) {
    repositories().publications.findById(publicationId);
    if (price < 0.01 || price > 100000.0) throw InvalidInputException("цена (от 0,01 до 100 000 BYN)");
    if (minStock < 0 || minStock > 1000000) throw InvalidInputException("порог остатка");
    for (unsigned char c : annotation)
        if (c < 0x20 || c == 0x7F) throw InvalidInputException("аннотация (недопустимые символы)");
    if (annotation.size() > 1200) throw InvalidInputException("аннотация (слишком длинная)");

    if (repositories().catalogItems.containsId(publicationId)) {
        repositories().catalogItems.findById(publicationId)->setData(price, minStock, annotation);
        Logger::info("CATALOG", std::format("Изменены параметры позиции каталога publicationId={}", publicationId));
        return;
    }
    repositories().catalogItems.add(std::make_shared<CatalogItem>(publicationId, price, minStock, annotation));
    Logger::info("CATALOG", std::format("Добавлена позиция каталога publicationId={}", publicationId));
}

void PublishingHouseCatalog::setCatalogCover(int publicationId, std::string png) {
    repositories().publications.findById(publicationId);
    if (!png.empty() && !isPngData(png)) throw InvalidInputException("обложка (ожидается изображение PNG)");
    if (png.size() > 3 * 1024 * 1024) throw InvalidInputException("обложка (файл больше 3 МБ)");
    CatalogItemPtr item;
    if (repositories().catalogItems.containsId(publicationId)) {
        item = repositories().catalogItems.findById(publicationId);
    } else {
        item = std::make_shared<CatalogItem>(catalogItem(publicationId));
        repositories().catalogItems.add(item);
    }
    item->setCover(std::move(png));
    Logger::info("CATALOG", std::format("Изменена обложка издания publicationId={}", publicationId));
}

CatalogOrder& PublishingHouseCatalog::createOrder(int publicationId, const std::string& customer, int quantity,
                                           int employeeId, const std::string& today) {
    repositories().publications.findById(publicationId);
    if (!inCatalog(publicationId)) throw PublishingException("Издание ещё не напечатано: его нет в каталоге");
    if (employeeId != 0) repositories().employees.findById(employeeId);
    if (customer.size() < 3 || !util::isValidTitle(customer, 120)) throw InvalidInputException("покупатель (не короче 2 символов)");
    if (quantity < 1) throw InvalidInputException("количество");
    if (const long long available = stockInfo(publicationId).available(); quantity > available) {
        throw PublishingException(std::format("На складе доступно только {} экз., а в заказе {}",
                                                std::max(0LL, available), quantity));
    }

    const double price = catalogItem(publicationId).getPrice();                                       
    auto order = std::make_shared<CatalogOrder>(repositories().catalogOrders.nextId(), publicationId, customer, quantity,
                                                price, today, employeeId);
    repositories().catalogOrders.add(order);
    Logger::info("ORDER", std::format("Создан заказ id={}, publicationId={}, quantity={}, employeeId={}",
                                       order->getId(), publicationId, quantity, employeeId));
    return *order;
}

void PublishingHouseCatalog::changeOrderStatus(int orderId, OrderStatus next) const {
    using enum OrderStatus;
    auto order = repositories().catalogOrders.findById(orderId);
    if (const auto allowed = allowedNext(order->getStatus()); !util::containsValue(allowed, next)) {
        throw PublishingException(std::format("Недопустимый переход статуса заказа: «{}» → «{}»",
                                                toString(order->getStatus()), toString(next)));
    }
    order->setStatus(next);                                                                   
    Logger::info("ORDER", std::format("Изменён статус заказа id={}, status={}", orderId, toString(next)));
}

void PublishingHouseCatalog::removeOrder(int orderId) {
    repositories().catalogOrders.removeById(orderId);
    Logger::info("ORDER", std::format("Удалён заказ id={}", orderId));
}

std::vector<CatalogOrderPtr> PublishingHouseCatalog::ordersOf(int publicationId) const {
    return repositories().catalogOrders.findIf([publicationId](const CatalogOrder& o) { return o.getPublicationId() == publicationId; });
}
