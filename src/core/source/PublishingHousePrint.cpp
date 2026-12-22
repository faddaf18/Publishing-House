                                                                   
#include <algorithm>
#include <format>
#include <utility>
#include "core/headers/EBook.h"
#include "core/headers/PrintBook.h"
#include "core/headers/PublishingHouse.h"
#include "core/headers/Utils.h"
#include "core/headers/Logger.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/InvalidInputException.h"

namespace {
template <typename T>
int three(const T& x, const T& y) {
    if (x < y) return -1;
    if (y < x) return 1;
    return 0;
}

void validatePrintProgressForStatus(PrintStatus status, long long printedPages, long long total) {
    using enum PrintStatus;
    const bool complete = printedPages == total;
    switch (status) {
        case New:
        case Approved:
            if (printedPages != 0)
                throw InvalidInputException(std::format("напечатано страниц (для статуса «{}» должно быть 0)", toString(status)));
            break;
        case Printing:
            if (complete)
                throw InvalidInputException("статус (всё напечатано — выберите «Переплёт» или дальше)");
            break;
        case Binding:
        case Ready:
        case Delivered:
            if (!complete)
                throw InvalidInputException(std::format("напечатано страниц (для статуса «{}» должен быть напечатан весь тираж: {})",
                                                        toString(status), total));
            break;
        case Cancelled:
            break;
    }
}

void validatePrintRequestData(const PrintRequestData& data, long long totalPages) {
    if (data.copies < 1 || data.copies > 1000000) {
        throw InvalidInputException("тираж (от 1 до 1 000 000)");
    }
    if (data.extraCosts < 0 || data.extraCosts > 1000000) {
        throw InvalidInputException("дополнительные расходы");
    }
    if (!data.note.empty() && !util::isValidTitle(data.note, 200)) {
        throw InvalidInputException("примечание");
    }
    int year;
    int month;
    int day;
    if (!util::parseIsoDate(data.createdDate, year, month, day)) {
        throw InvalidInputException("дата создания");
    }
    if (!util::parseIsoDate(data.plannedDate, year, month, day)) {
        throw InvalidInputException("плановая дата");
    }
    if (data.plannedDate < data.createdDate) {
        throw InvalidInputException("плановая дата (раньше даты создания)");
    }
    if (data.printedPages < 0 || data.printedPages > totalPages) {
        throw InvalidInputException(std::format("напечатано страниц (от 0 до {})", totalPages));
    }
    validatePrintProgressForStatus(data.status, data.printedPages, totalPages);
}

void checkShopData(const std::string& name, const std::string& city, const std::string& address,
                   double pricePerPage, double setupFee) {
    if (!util::isValidTitle(name, 100) || name.size() < 3) throw InvalidInputException("название типографии (не короче 2 символов)");
    if (!util::isValidName(city, 40)) throw InvalidInputException("город (только буквы, пробел, дефис)");
    if (!util::isValidTitle(address, 150)) throw InvalidInputException("адрес");
    if (pricePerPage <= 0 || pricePerPage > 10) throw InvalidInputException("цена за страницу (от 0,001 до 10 BYN)");
    if (setupFee < 0 || setupFee > 100000) throw InvalidInputException("стоимость приладки");
}
}

                                               

void PublishingHousePrint::addPrintShop(const std::string& name, const std::string& city,
                                   const std::string& address, double pricePerPage, double setupFee) {
    checkShopData(name, city, address, pricePerPage, setupFee);
    repositories().printShops.add(std::make_shared<PrintShop>(repositories().printShops.nextId(), name, city, address, pricePerPage, setupFee));
    Logger::info("PRINT_SHOP", "Добавлена типография");
}

void PublishingHousePrint::updatePrintShop(int id, const std::string& name, const std::string& city,
                                      const std::string& address, double pricePerPage, double setupFee) const {
    auto shop = repositories().printShops.findById(id);
    checkShopData(name, city, address, pricePerPage, setupFee);
    *shop = PrintShop(id, name, city, address, pricePerPage, setupFee);
    Logger::info("PRINT_SHOP", std::format("Изменена типография id={}", id));
}

int PublishingHousePrint::shopUsage(int shopId) const {
    int n = 0;
    for (const auto& r : repositories().printRequests) if (r->getShopId() == shopId) ++n;
    return n;
}

void PublishingHousePrint::removePrintShop(int id) {
    auto shop = repositories().printShops.findById(id);
    if (const int used = shopUsage(id); used > 0) {
        throw PublishingException(std::format("По типографии «{}» есть заявки ({}), удалить её нельзя",
                                                shop->getName(), used));
    }
    repositories().printShops.removeById(id);
    Logger::info("PRINT_SHOP", std::format("Удалена типография id={}", id));
}

                                                     

PrintRequest& PublishingHousePrint::createPrintRequest(const PrintRequestCreation& data, int employeeId,
                                                  const std::string& today) {
    const int publicationId = data.publicationId;
    const int shopId = data.shopId;
    const long long copies = data.copies;
    const BindingType binding = data.binding;
    const PrintPriority priority = data.priority;
    const double extraCosts = data.extraCosts;
    const std::string& note = data.note;
    auto publication = repositories().publications.findById(publicationId);
    auto book = std::dynamic_pointer_cast<PrintBook>(publication);
    if (!book) throw InvalidInputException("издание (электронную книгу печатать не нужно)");
    repositories().printShops.findById(shopId);
    if (employeeId != 0) repositories().employees.findById(employeeId);
    if (copies < 1 || copies > 1000000) throw InvalidInputException("тираж (от 1 до 1 000 000)");
    if (extraCosts < 0 || extraCosts > 1000000) throw InvalidInputException("дополнительные расходы");
    if (!note.empty() && !util::isValidTitle(note, 200)) throw InvalidInputException("примечание");

    auto request = std::make_shared<PrintRequest>(PrintRequestInit{
        repositories().printRequests.nextId(), publicationId, shopId, employeeId, copies, book->getPageCount(), binding,
        priority, today, util::addDays(today, calcPrintDays(copies, binding, priority)), note, extraCosts});
    request->addEvent({today, PrintStatus::New, employeeId, "Заявка создана", PrintStatus::New, 0, extraCosts});
    repositories().printRequests.add(request);
    Logger::info("PRINT_REQUEST", std::format("Создана заявка на печать id={}, publicationId={}, employeeId={}",
                                                request->getId(), publicationId, employeeId));
    return *request;
}

void PublishingHousePrint::updatePrintRequest(int id, const PrintRequestUpdate& data, int employeeId,
                                         const std::string& today) const {
    const int shopId = data.shopId;
    const long long copies = data.copies;
    const BindingType binding = data.binding;
    const PrintPriority priority = data.priority;
    const double extraCosts = data.extraCosts;
    const std::string& note = data.note;
    auto r = repositories().printRequests.findById(id);
    repositories().printShops.findById(shopId);
    if (employeeId != 0) repositories().employees.findById(employeeId);
    if (copies < 1 || copies > 1000000) throw InvalidInputException("тираж (от 1 до 1 000 000)");
    if (extraCosts < 0 || extraCosts > 1000000) throw InvalidInputException("дополнительные расходы");
    if (!note.empty() && !util::isValidTitle(note, 200)) throw InvalidInputException("примечание");
    if (r->isFinal()) throw PublishingException("Заявка завершена, изменить её нельзя");

    const bool paramsChanged = shopId != r->getShopId() || copies != r->getCopies() ||
                               binding != r->getBinding() || priority != r->getPriority();
    if (paramsChanged &&
        r->getStatus() != PrintStatus::New && r->getStatus() != PrintStatus::Approved)
        throw PublishingException("Тираж, типографию, переплёт и срочность нельзя менять после начала печати");

    if (paramsChanged) {
        r->setShopId(shopId);
        r->setCopies(copies);
        r->setBinding(binding);
        r->setPriority(priority);
        r->setPlannedDate(util::addDays(r->getCreatedDate(), calcPrintDays(copies, binding, priority)));
    }
    if (extraCosts != r->getExtraCosts()) {                                                                 
        const double before = r->getExtraCosts();
        const PrintEvent snapshot{today, r->getStatus(), employeeId,
                                  std::format("Доп. расходы: {} → {} BYN", util::formatMoney(before), util::formatMoney(extraCosts)),
                                  r->getStatus(), r->getPrintedPages(), before};
        r->setExtraCosts(extraCosts);
        r->addEvent(snapshot);
    }
    r->setNote(note);
    Logger::info("PRINT_REQUEST", std::format("Изменена заявка на печать id={}, employeeId={}", id, employeeId));
}

void PublishingHousePrint::changePrintStatus(int id, PrintStatus next, int employeeId, const std::string& today,
                                        const std::string& note) const {
    using enum PrintStatus;
    auto r = repositories().printRequests.findById(id);
    if (employeeId != 0) repositories().employees.findById(employeeId);
    if (const auto allowed = allowedNext(r->getStatus()); !util::containsValue(allowed, next)) {
        throw PublishingException(std::format("Недопустимый переход статуса: «{}» → «{}»",
                                                toString(r->getStatus()), toString(next)));
    }
    if (next == Binding && r->getPrintedPages() < r->totalPages())
        throw PublishingException(std::format("Печать ещё не завершена: напечатано {} из {} стр.", r->getPrintedPages(), r->totalPages()));
    if (!note.empty() && !util::isValidTitle(note, 200)) throw InvalidInputException("примечание");
    const PrintEvent event{today, next, employeeId, note.empty() ? std::string(toString(next)) : note,
                           r->getStatus(), r->getPrintedPages(), r->getExtraCosts()};
    r->setStatus(next);
    r->addEvent(event);
    Logger::info("PRINT_REQUEST", std::format("Изменён статус заявки id={}, status={}, employeeId={}",
                                                id, toString(next), employeeId));
}

void PublishingHousePrint::updatePrintProgress(int id, long long printedPages, int employeeId, const std::string& today) const {
    using enum PrintStatus;
    auto r = repositories().printRequests.findById(id);
    if (employeeId != 0) repositories().employees.findById(employeeId);
    if (r->getStatus() != Approved && r->getStatus() != Printing)
        throw PublishingException("Ход печати можно менять, когда заявка «Согласована» или «Печатается»");
    if (printedPages < 0)
        throw InvalidInputException("напечатано страниц (не может быть меньше нуля)");
    if (printedPages > r->totalPages())
        throw InvalidInputException(std::format("напечатано страниц (больше, чем в тираже: {})", r->totalPages()));
    if (printedPages == r->getPrintedPages()) return;                          

    const PrintStatus before = r->getStatus();
    const long long beforePrinted = r->getPrintedPages();
    const double beforeExtra = r->getExtraCosts();
    r->setPrintedPages(printedPages);
    std::string note;
    if (before == Approved && printedPages > 0) {
        r->setStatus(Printing);
        note = "; печать начата";
    }
    if (printedPages == r->totalPages()) {
        r->setStatus(Binding);
        note += "; печать завершена, начат переплёт";
    }
                                                                   
    r->addEvent({today, r->getStatus(), employeeId,
                 std::format("Напечатано {} из {} стр. ({} %){}", printedPages, r->totalPages(), r->progressPercent(), note),
                 before, beforePrinted, beforeExtra});
    Logger::info("PRINT_REQUEST", std::format("Обновлен ход печати заявки id={}, pages={}, employeeId={}",
                                                id, printedPages, employeeId));
}

std::string PublishingHousePrint::undoPrintAction(int id) const {
    auto r = repositories().printRequests.findById(id);
    if (r->getHistory().size() < 2) throw PublishingException("Отменять нечего: в истории только создание заявки");
    if (!r->canUndo())
        throw PublishingException("Это действие нельзя отменить: оно записано старой версией программы");
    const PrintEvent undone = r->undoLast();
    Logger::warning("PRINT_REQUEST", std::format("Отменено последнее действие заявки id={}", id));
    return undone.note;
}

void PublishingHousePrint::removePrintRequest(int id) {
    if (const auto r = repositories().printRequests.findById(id);
        r->getStatus() == PrintStatus::Printing || r->getStatus() == PrintStatus::Binding)
        throw PublishingException("Заявка в работе (печать или переплёт), удалить её нельзя");
    repositories().printRequests.removeById(id);
    Logger::info("PRINT_REQUEST", std::format("Удалена заявка на печать id={}", id));
}

double PublishingHousePrint::printEstimate(int requestId) const {
    auto r = repositories().printRequests.findById(requestId);
    return r->estimate(*repositories().printShops.findById(r->getShopId()));
}

double PublishingHousePrint::printSpent(int requestId) const {
    auto r = repositories().printRequests.findById(requestId);
    return r->spent(*repositories().printShops.findById(r->getShopId()));
}

namespace {
std::string requestTitle(const PublishingHouseData& data, const PrintRequest& request) {
    return util::toLowerUtf8(data.publications.findById(request.getPublicationId())->getTitle());
}

double requestEstimate(const PublishingHouseData& data, const PrintRequest& request) {
    return request.estimate(*data.printShops.findById(request.getShopId()));
}

double requestSpent(const PublishingHouseData& data, const PrintRequest& request) {
    return request.spent(*data.printShops.findById(request.getShopId()));
}

int comparePrintRequests(const PublishingHouseData& data, PrintSortKey key,
                         const PrintRequest& a, const PrintRequest& b) {
    using enum PrintSortKey;
    switch (key) {
        case Id:        return three(a.getId(), b.getId());
        case Publication: return three(requestTitle(data, a), requestTitle(data, b));
        case Status:    return three(util::toUnderlying(a.getStatus()), util::toUnderlying(b.getStatus()));
        case Planned:   return three(a.getPlannedDate(), b.getPlannedDate());
        case Progress:  return three(a.progressPercent(), b.progressPercent());
        case Estimate:  return three(requestEstimate(data, a), requestEstimate(data, b));
        case Spent:     return three(requestSpent(data, a), requestSpent(data, b));
    }
    return 0;
}
}  // namespace

void PublishingHousePrint::sortPrintRequests(PrintSortKey key, bool ascending) {
    repositories().printRequests.sortBy([&data = repositories(), key, ascending](const PrintRequestPtr& a,
                                                                              const PrintRequestPtr& b) {
        const int c = comparePrintRequests(data, key, *a, *b);
        if (c == 0) return a->getId() < b->getId();
        return ascending ? c < 0 : c > 0;
    });
}

                                                                                                         
std::string PublishingHousePrint::editPrintRequest(int id, const PrintRequestData& d, int employeeId,
                                              const std::string& today) const {
    auto r = repositories().printRequests.findById(id);
    auto publication = repositories().publications.findById(d.publicationId);
    auto book = std::dynamic_pointer_cast<PrintBook>(publication);
    if (!book) throw InvalidInputException("издание (печатать можно только печатную книгу)");
    auto shop = repositories().printShops.findById(d.shopId);
    if (employeeId != 0) repositories().employees.findById(employeeId);
    if (d.creatorId != 0) repositories().employees.findById(d.creatorId);
    const bool publicationChanged = d.publicationId != r->getPublicationId();
    const int pages = publicationChanged ? book->getPageCount() : r->getPagesPerCopy();
    const long long total = d.copies * pages;
    validatePrintRequestData(d, total);

                                   
    std::vector<std::string> changes;
    auto changed = [&changes](const std::string& what, const std::string& from, const std::string& to) {
        if (from != to) changes.emplace_back(std::format("{}: {} → {}", what, from, to));
    };
    changed("издание", repositories().publications.findById(r->getPublicationId())->getTitle(), publication->getTitle());
    changed("типография", repositories().printShops.findById(r->getShopId())->getName(), shop->getName());
    changed("тираж", std::to_string(r->getCopies()), std::to_string(d.copies));
    changed("переплёт", toString(r->getBinding()), toString(d.binding));
    changed("срочность", toString(r->getPriority()), toString(d.priority));
    changed("статус", toString(r->getStatus()), toString(d.status));
    changed("напечатано", std::to_string(r->getPrintedPages()), std::to_string(d.printedPages));
    changed("доп. расходы", util::formatMoney(r->getExtraCosts()), util::formatMoney(d.extraCosts));
    changed("дата создания", util::isoToRu(r->getCreatedDate()), util::isoToRu(d.createdDate));
    changed("плановая дата", util::isoToRu(r->getPlannedDate()), util::isoToRu(d.plannedDate));
    changed("создатель", employeeName(r->getEmployeeId()), employeeName(d.creatorId));
    if (r->getNote() != d.note) changes.emplace_back("примечание изменено");
    if (changes.empty()) return "";

    const PrintStatus prevStatus = r->getStatus();
    const long long prevPrinted = r->getPrintedPages();
    const double prevExtra = r->getExtraCosts();
    r->setPublicationId(d.publicationId);
    r->setPagesPerCopy(pages);
    r->setShopId(d.shopId);
    r->setCopies(d.copies);
    r->setBinding(d.binding);
    r->setPriority(d.priority);
    r->setStatus(d.status);
    r->setPrintedPages(d.printedPages);
    r->setExtraCosts(d.extraCosts);
    r->setCreatedDate(d.createdDate);
    r->setPlannedDate(d.plannedDate);
    r->setCreatorId(d.creatorId);
    r->setNote(d.note);

    std::string description = "Изменено вручную";
    for (std::size_t i = 0; i < changes.size(); ++i) {
        description = std::format("{}{}{}", description, i == 0 ? ": " : "; ", changes[i]);
    }
    r->addEvent({today, d.status, employeeId, description, prevStatus, prevPrinted, prevExtra});
    Logger::info("PRINT_REQUEST", std::format("Отредактирована заявка на печать id={}, employeeId={}",
                                                id, employeeId));
    return description;
}
