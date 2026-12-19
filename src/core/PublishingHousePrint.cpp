                                                                   
#include <algorithm>
#include <utility>
#include "EBook.h"
#include "Exceptions.h"
#include "PrintBook.h"
#include "PublishingHouse.h"
#include "Utils.h"

namespace {
template <typename T>
int three(const T& x, const T& y) { return x < y ? -1 : (y < x ? 1 : 0); }

void validatePrintProgressForStatus(PrintStatus status, long long printedPages, long long total) {
    const bool complete = printedPages == total;
    switch (status) {
        case PrintStatus::New:
        case PrintStatus::Approved:
            if (printedPages != 0)
                throw InvalidInputException(std::string("напечатано страниц (для статуса «") + toString(status) +
                                            "» должно быть 0)");
            break;
        case PrintStatus::Printing:
            if (complete)
                throw InvalidInputException("статус (всё напечатано — выберите «Переплёт» или дальше)");
            break;
        case PrintStatus::Binding:
        case PrintStatus::Ready:
        case PrintStatus::Delivered:
            if (!complete)
                throw InvalidInputException(std::string("напечатано страниц (для статуса «") + toString(status) +
                                            "» должен быть напечатан весь тираж: " + std::to_string(total) + ")");
            break;
        case PrintStatus::Cancelled:
            break;
    }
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

                                               

void PublishingHouse::addPrintShop(const std::string& name, const std::string& city,
                                   const std::string& address, double pricePerPage, double setupFee) {
    checkShopData(name, city, address, pricePerPage, setupFee);
    printShops_.add(std::make_shared<PrintShop>(printShops_.nextId(), name, city, address, pricePerPage, setupFee));
}

void PublishingHouse::updatePrintShop(int id, const std::string& name, const std::string& city,
                                      const std::string& address, double pricePerPage, double setupFee) {
    auto shop = printShops_.findById(id);
    checkShopData(name, city, address, pricePerPage, setupFee);
    *shop = PrintShop(id, name, city, address, pricePerPage, setupFee);
}

int PublishingHouse::shopUsage(int shopId) const {
    int n = 0;
    for (const auto& r : printRequests_) if (r->getShopId() == shopId) ++n;
    return n;
}

void PublishingHouse::removePrintShop(int id) {
    auto shop = printShops_.findById(id);
    const int used = shopUsage(id);
    if (used > 0)
        throw PublishingException("По типографии «" + shop->getName() + "» есть заявки (" +
                                  std::to_string(used) + "), удалить её нельзя");
    printShops_.removeById(id);
}

                                                     

PrintRequest& PublishingHouse::createPrintRequest(int publicationId, int shopId, long long copies,
                                                  BindingType binding, PrintPriority priority,
                                                  double extraCosts, const std::string& note,
                                                  int employeeId, const std::string& today) {
    auto publication = publications_.findById(publicationId);
    auto book = std::dynamic_pointer_cast<PrintBook>(publication);
    if (!book) throw InvalidInputException("издание (электронную книгу печатать не нужно)");
    printShops_.findById(shopId);
    if (employeeId != 0) employees_.findById(employeeId);
    if (copies < 1 || copies > 1000000) throw InvalidInputException("тираж (от 1 до 1 000 000)");
    if (extraCosts < 0 || extraCosts > 1000000) throw InvalidInputException("дополнительные расходы");
    if (!note.empty() && !util::isValidTitle(note, 200)) throw InvalidInputException("примечание");

    auto request = std::make_shared<PrintRequest>(
        printRequests_.nextId(), publicationId, shopId, employeeId, copies, book->getPageCount(), binding,
        priority, today, util::addDays(today, calcPrintDays(copies, binding, priority)), note, extraCosts);
    request->addEvent({today, PrintStatus::New, employeeId, "Заявка создана", PrintStatus::New, 0, extraCosts});
    printRequests_.add(request);
    return *request;
}

void PublishingHouse::updatePrintRequest(int id, int shopId, long long copies, BindingType binding,
                                         PrintPriority priority, double extraCosts, const std::string& note,
                                         int employeeId, const std::string& today) {
    auto r = printRequests_.findById(id);
    printShops_.findById(shopId);
    if (employeeId != 0) employees_.findById(employeeId);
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
                                  "Доп. расходы: " + util::formatMoney(before) + " → " + util::formatMoney(extraCosts) + " BYN",
                                  r->getStatus(), r->getPrintedPages(), before};
        r->setExtraCosts(extraCosts);
        r->addEvent(snapshot);
    }
    r->setNote(note);
}

void PublishingHouse::changePrintStatus(int id, PrintStatus next, int employeeId, const std::string& today,
                                        const std::string& note) {
    auto r = printRequests_.findById(id);
    if (employeeId != 0) employees_.findById(employeeId);
    const auto allowed = allowedNext(r->getStatus());
    if (std::find(allowed.begin(), allowed.end(), next) == allowed.end())
        throw PublishingException(std::string("Недопустимый переход статуса: «") + toString(r->getStatus()) +
                                  "» → «" + toString(next) + "»");
    if (next == PrintStatus::Binding && r->getPrintedPages() < r->totalPages())
        throw PublishingException("Печать ещё не завершена: напечатано " + std::to_string(r->getPrintedPages()) +
                                  " из " + std::to_string(r->totalPages()) + " стр.");
    if (!note.empty() && !util::isValidTitle(note, 200)) throw InvalidInputException("примечание");
    const PrintEvent event{today, next, employeeId, note.empty() ? std::string(toString(next)) : note,
                           r->getStatus(), r->getPrintedPages(), r->getExtraCosts()};
    r->setStatus(next);
    r->addEvent(event);
}

void PublishingHouse::updatePrintProgress(int id, long long printedPages, int employeeId, const std::string& today) {
    auto r = printRequests_.findById(id);
    if (employeeId != 0) employees_.findById(employeeId);
    if (r->getStatus() != PrintStatus::Approved && r->getStatus() != PrintStatus::Printing)
        throw PublishingException("Ход печати можно менять, когда заявка «Согласована» или «Печатается»");
    if (printedPages < 0)
        throw InvalidInputException("напечатано страниц (не может быть меньше нуля)");
    if (printedPages > r->totalPages())
        throw InvalidInputException("напечатано страниц (больше, чем в тираже: " + std::to_string(r->totalPages()) + ")");
    if (printedPages == r->getPrintedPages()) return;                          

    const PrintStatus before = r->getStatus();
    const long long beforePrinted = r->getPrintedPages();
    const double beforeExtra = r->getExtraCosts();
    r->setPrintedPages(printedPages);
    std::string note;
    if (before == PrintStatus::Approved && printedPages > 0) {
        r->setStatus(PrintStatus::Printing);
        note = "; печать начата";
    }
    if (printedPages == r->totalPages()) {
        r->setStatus(PrintStatus::Binding);
        note += "; печать завершена, начат переплёт";
    }
                                                                   
    r->addEvent({today, r->getStatus(), employeeId,
                 "Напечатано " + std::to_string(printedPages) + " из " + std::to_string(r->totalPages()) +
                     " стр. (" + std::to_string(r->progressPercent()) + " %)" + note,
                 before, beforePrinted, beforeExtra});
}

std::string PublishingHouse::undoPrintAction(int id) {
    auto r = printRequests_.findById(id);
    if (r->getHistory().size() < 2) throw PublishingException("Отменять нечего: в истории только создание заявки");
    if (!r->canUndo())
        throw PublishingException("Это действие нельзя отменить: оно записано старой версией программы");
    const PrintEvent undone = r->undoLast();
    return undone.note;
}

void PublishingHouse::removePrintRequest(int id) {
    auto r = printRequests_.findById(id);
    if (r->getStatus() == PrintStatus::Printing || r->getStatus() == PrintStatus::Binding)
        throw PublishingException("Заявка в работе (печать или переплёт), удалить её нельзя");
    printRequests_.removeById(id);
}

double PublishingHouse::printEstimate(int requestId) const {
    auto r = printRequests_.findById(requestId);
    return r->estimate(*printShops_.findById(r->getShopId()));
}

double PublishingHouse::printSpent(int requestId) const {
    auto r = printRequests_.findById(requestId);
    return r->spent(*printShops_.findById(r->getShopId()));
}

void PublishingHouse::sortPrintRequests(PrintSortKey key, bool ascending) {
    printRequests_.sortBy([this, key, ascending](const PrintRequestPtr& a, const PrintRequestPtr& b) {
        int c = 0;
        switch (key) {
            case PrintSortKey::Id: c = three(a->getId(), b->getId()); break;
            case PrintSortKey::Publication: {
                auto title = [this](const PrintRequestPtr& r) {
                    return util::toLowerUtf8(publications_.findById(r->getPublicationId())->getTitle());
                };
                c = three(title(a), title(b));
                break;
            }
            case PrintSortKey::Status:
                c = three(static_cast<int>(a->getStatus()), static_cast<int>(b->getStatus())); break;
            case PrintSortKey::Planned: c = three(a->getPlannedDate(), b->getPlannedDate()); break;
            case PrintSortKey::Progress: c = three(a->progressPercent(), b->progressPercent()); break;
            case PrintSortKey::Estimate:                                                                        
                c = three(a->estimate(*printShops_.findById(a->getShopId())),
                          b->estimate(*printShops_.findById(b->getShopId())));
                break;
            case PrintSortKey::Spent:
                c = three(a->spent(*printShops_.findById(a->getShopId())),
                          b->spent(*printShops_.findById(b->getShopId())));
                break;
        }
        if (c == 0) return a->getId() < b->getId();
        return ascending ? c < 0 : c > 0;
    });
}

                                                                                                         
std::string PublishingHouse::editPrintRequest(int id, const PrintRequestData& d, int employeeId,
                                              const std::string& today) {
    auto r = printRequests_.findById(id);
    auto publication = publications_.findById(d.publicationId);
    auto book = std::dynamic_pointer_cast<PrintBook>(publication);
    if (!book) throw InvalidInputException("издание (печатать можно только печатную книгу)");
    auto shop = printShops_.findById(d.shopId);
    if (employeeId != 0) employees_.findById(employeeId);
    if (d.creatorId != 0) employees_.findById(d.creatorId);
    if (d.copies < 1 || d.copies > 1000000) throw InvalidInputException("тираж (от 1 до 1 000 000)");
    if (d.extraCosts < 0 || d.extraCosts > 1000000) throw InvalidInputException("дополнительные расходы");
    if (!d.note.empty() && !util::isValidTitle(d.note, 200)) throw InvalidInputException("примечание");
    int y, m, day;
    if (!util::parseIsoDate(d.createdDate, y, m, day)) throw InvalidInputException("дата создания");
    if (!util::parseIsoDate(d.plannedDate, y, m, day)) throw InvalidInputException("плановая дата");
    if (d.plannedDate < d.createdDate) throw InvalidInputException("плановая дата (раньше даты создания)");

    const bool publicationChanged = d.publicationId != r->getPublicationId();
    const int pages = publicationChanged ? book->getPageCount() : r->getPagesPerCopy();
    const long long total = d.copies * pages;
    if (d.printedPages < 0 || d.printedPages > total)
        throw InvalidInputException("напечатано страниц (от 0 до " + std::to_string(total) + ")");

                                                 
    validatePrintProgressForStatus(d.status, d.printedPages, total);

                                   
    std::vector<std::string> changes;
    auto changed = [&changes](const std::string& what, const std::string& from, const std::string& to) {
        if (from != to) changes.push_back(what + ": " + from + " → " + to);
    };
    changed("издание", publications_.findById(r->getPublicationId())->getTitle(), publication->getTitle());
    changed("типография", printShops_.findById(r->getShopId())->getName(), shop->getName());
    changed("тираж", std::to_string(r->getCopies()), std::to_string(d.copies));
    changed("переплёт", toString(r->getBinding()), toString(d.binding));
    changed("срочность", toString(r->getPriority()), toString(d.priority));
    changed("статус", toString(r->getStatus()), toString(d.status));
    changed("напечатано", std::to_string(r->getPrintedPages()), std::to_string(d.printedPages));
    changed("доп. расходы", util::formatMoney(r->getExtraCosts()), util::formatMoney(d.extraCosts));
    changed("дата создания", util::isoToRu(r->getCreatedDate()), util::isoToRu(d.createdDate));
    changed("плановая дата", util::isoToRu(r->getPlannedDate()), util::isoToRu(d.plannedDate));
    changed("создатель", employeeName(r->getEmployeeId()), employeeName(d.creatorId));
    if (r->getNote() != d.note) changes.push_back("примечание изменено");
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
    for (size_t i = 0; i < changes.size(); ++i) description += (i == 0 ? ": " : "; ") + changes[i];
    r->addEvent({today, d.status, employeeId, description, prevStatus, prevPrinted, prevExtra});
    return description;
}
