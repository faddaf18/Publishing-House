#include <utility>
                                                                               
#include <algorithm>
#include <map>
#include <sstream>
#include <format>
#include "core/headers/EBook.h"
#include "core/headers/PrintBook.h"
#include "core/headers/PublishingHouse.h"
#include "core/headers/Utils.h"
#include "core/headers/EnumUtils.h"

namespace {
std::string E(const std::string& s) { return util::htmlEscape(s); }

const char* const kBodyStyle = "font-family:'Times New Roman',serif; font-size:12pt; color:#000000;";
const char* const kTh = "background-color:#EFE6D3; padding:4px;";

std::string row(const std::string& label, const std::string& value) {
    return std::format(R"html(<tr><td width="38%" style="padding:3px;"><b>{}</b></td><td style="padding:3px;">{}</td></tr>)html",
                       E(label), value);
}

std::string signatureCell(const std::string& title, const std::string& name, bool has, const char* image) {
    std::string html = std::format(R"html(<td width="50%" valign="top"><b>{}</b><br>{}<br><br>)html",
                                   E(title), E(name));
    if (has) {
        html += std::format(R"html(<img src="{}" width="200" height="80"><br>)html", image);
    } else {
        html += R"html(<br><br>)html";
    }
    html += R"html(_______________________<br><span style="font-size:9pt;">(подпись)</span></td>)html";
    return html;
}


int statisticCount(const std::map<int, int>& counts, int key) {
    const auto found = counts.find(key);
    return found == counts.end() ? 0 : found->second;
}

struct PublicationStatistics {
    int printBooks = 0;
    int eBooks = 0;
};

PublicationStatistics collectPublicationStatistics(const Repository<Publication>& publications) {
    PublicationStatistics result;
    for (const auto& publication : publications) {
        if (dynamic_cast<const PrintBook*>(publication.get())) {
            ++result.printBooks;
        } else {
            ++result.eBooks;
        }
    }
    return result;
}

struct ContractStatistics {
    std::map<int, int> countsByStatus;
    double royaltySum = 0;
    int signedByBoth = 0;
};

ContractStatistics collectContractStatistics(const Repository<Contract>& contracts) {
    ContractStatistics result;
    for (const auto& contract : contracts) {
        ++result.countsByStatus[util::toUnderlying(contract->getStatus())];
        result.royaltySum += contract->getRoyaltyPercent();
        if (contract->hasAuthorSignature() && contract->hasEmployeeSignature()) {
            ++result.signedByBoth;
        }
    }
    return result;
}

struct PrintStatistics {
    std::map<int, int> countsByStatus;
    long long copies = 0;
    long long printedPages = 0;
    long long totalPages = 0;
    double estimateSum = 0;
    double spentSum = 0;
    std::map<int, std::pair<int, double>> byShop;
};

PrintStatistics collectPrintStatistics(const Repository<PrintRequest>& requests,
                                       const Repository<PrintShop>& shops) {
    PrintStatistics result;
    for (const auto& request : requests) {
        ++result.countsByStatus[util::toUnderlying(request->getStatus())];
        const auto shop = shops.findById(request->getShopId());
        const double spent = request->spent(*shop);
        if (request->getStatus() != PrintStatus::Cancelled) {
            result.copies += request->getCopies();
            result.totalPages += request->totalPages();
            result.estimateSum += request->estimate(*shop);
        }
        result.printedPages += request->getPrintedPages();
        result.spentSum += spent;
        ++result.byShop[shop->getId()].first;
        result.byShop[shop->getId()].second += spent;
    }
    return result;
}

}

std::string PublishingHouseCatalog::buildContractHtml(int contractId, const std::string& today,
                                               const std::string& preparedBy) const {
    auto c = repositories().contracts.findById(contractId);
    const Author& a = *c->getAuthor();
    const Publication& p = *c->getPublication();
    std::string who = employeeName(c->getEmployeeId());
    std::string whoFull = who;
    if (c->getEmployeeId() != 0 && repositories().employees.containsId(c->getEmployeeId())) {
        whoFull = std::format("{}, {}", who, repositories().employees.findById(c->getEmployeeId())->getPosition());
    }
    const long total = util::daysBetween(c->getSignDate(), c->getExpiryDate());

    std::ostringstream os;
    os << R"html(<html><body style=")html" << kBodyStyle << R"html(">)html";
    os << R"html(<h2 align="center">АВТОРСКИЙ ДОГОВОР № )html" << c->getId() << "</h2>";
    os << R"html(<table width="100%" border="0"><tr><td>г. Минск</td><td align="right">)html"
       << util::isoToRu(c->getSignDate()) << "</td></tr></table><br>";
    os << R"html(<p align="justify">Книжное издательство (далее – Издательство) в лице )html" << E(whoFull)
       << ", с одной стороны, и " << E(a.getFullName())
       << " (далее – Автор), с другой стороны, заключили настоящий договор о нижеследующем.</p>";

    os << "<h3>1. Предмет договора</h3>";
    os << R"html(<p align="justify">Автор передаёт Издательству право на издание произведения «)html" << E(p.getTitle())
       << "» (жанр: " << E(p.getGenre()) << ", год: " << p.getYear() << "), а Издательство обязуется выпустить его в форме ";
    const bool isPrint = dynamic_cast<const PrintBook*>(&p) != nullptr;
    os << (isPrint ? "печатной книги" : "электронной книги") << ".</p>";

    os << R"html(<h3>2. Параметры издания</h3><table width="100%" border="1" cellspacing="0" cellpadding="3">)html";
    if (auto pb = dynamic_cast<const PrintBook*>(&p)) {
        os << row("Тип издания", "печатная книга") << row("Объём", std::format("{} стр.", pb->getPageCount()))
           << row("Обложка", E(toString(pb->getCoverType()))) << row("Тираж", std::format("{} экз.", pb->getPrintRun()));
    } else if (auto eb = dynamic_cast<const EBook*>(&p)) {
        os << row("Тип издания", "электронная книга") << row("Формат файла", E(toString(eb->getFormat())))
           << row("Размер файла", std::format("{} МБ", util::formatMoney(eb->getFileSizeMb())));
    }
    os << row("Себестоимость выпуска", std::format("{} BYN", util::formatMoney(p.calculateCost())))
       << row("Срок производства", std::format("{} дн.", p.productionDays())) << "</table>";

    os << "<h3>3. Вознаграждение Автора</h3>";
    os << R"html(<p align="justify">Издательство выплачивает Автору роялти в размере )html" << util::formatMoney(c->getRoyaltyPercent())
       << " % от выручки от продаж издания. С каждых 1 000,00 BYN выручки Автор получает "
       << util::formatMoney(c->calculateRoyalty(1000.0)) << " BYN; например, при выручке 10 000,00 BYN гонорар составит "
       << util::formatMoney(c->calculateRoyalty(10000.0)) << " BYN.</p>";

    os << "<h3>4. Срок действия</h3>";
    os << R"html(<p align="justify">Договор вступает в силу )html" << util::isoToRu(c->getSignDate()) << " и действует до "
       << util::isoToRu(c->getExpiryDate()) << " (всего " << total << " дн.). Текущий статус договора: "
       << E(toString(c->getStatus())) << ".</p>";

    os << "<h3>5. Заключительные положения</h3>";
    os << R"html(<p align="justify">Договор составлен в двух экземплярах, имеющих одинаковую силу, по одному для каждой из сторон. )html"
          "Изменения и дополнения действительны, если они оформлены письменно и подписаны обеими сторонами.</p>";

    os << R"html(<h3>6. Реквизиты сторон</h3><table width="100%" border="0" cellpadding="3"><tr>)html"
       << R"html(<td width="50%" valign="top"><b>Издательство</b><br>)html" << E(whoFull) << "</td>"
       << R"html(<td width="50%" valign="top"><b>Автор</b><br>)html" << E(a.getFullName()) << "<br>Email: "
       << (a.getEmail().empty() ? "не указан" : E(a.getEmail())) << "<br>Телефон: "
       << (a.getPhone().empty() ? "не указан" : E(a.getPhone())) << "</td></tr></table><br>";

    os << R"html(<h3>Подписи сторон</h3><table width="100%" border="0" cellpadding="4"><tr>)html"
       << signatureCell("Издательство", who, c->hasEmployeeSignature(), "sig_employee")
       << signatureCell("Автор", a.getFullName(), c->hasAuthorSignature(), "sig_author") << "</tr></table>";

    os << R"html(<p style="font-size:9pt; color:#555555;">Документ сформирован )html" << util::isoToRu(today) << " ("
       << E(preparedBy) << ").</p></body></html>";
    return os.str();
}

std::string PublishingHouseCatalog::buildPrintOrderHtml(int requestId, const std::string& today,
                                                 const std::string& preparedBy) const {
    auto r = repositories().printRequests.findById(requestId);
    auto pub = repositories().publications.findById(r->getPublicationId());
    auto shop = repositories().printShops.findById(r->getShopId());
    const double estimate = r->estimate(*shop);
    const double spent = r->spent(*shop);

    std::ostringstream os;
    os << R"html(<html><body style=")html" << kBodyStyle << R"html(">)html";
    os << R"html(<h2 align="center">НАРЯД-ЗАКАЗ НА ПЕЧАТЬ № )html" << r->getId() << "</h2>";
    os << R"html(<p align="center">Статус: <b>)html" << E(toString(r->getStatus())) << "</b></p>";
    os << R"html(<table width="100%" border="1" cellspacing="0" cellpadding="3">)html";
    os << row("Издание", std::format("«{}»", E(pub->getTitle())))
       << row("Автор", E(repositories().authors.findById(pub->getAuthorId())->getFullName()))
       << row("Тираж", std::format("{} экз.", r->getCopies()))
       << row("Страниц в книге", std::format("{}", r->getPagesPerCopy()))
       << row("Всего страниц тиража", std::format("{}", r->totalPages()))
       << row("Тип переплёта", E(toString(r->getBinding())))
       << row("Срочность", E(toString(r->getPriority())))
       << row("Типография", std::format("{}, {}, {}", E(shop->getName()), E(shop->getCity()), E(shop->getAddress())))
       << row("Создана", std::format("{} ({})", util::isoToRu(r->getCreatedDate()), E(employeeName(r->getEmployeeId()))))
       << row("Плановая дата готовности", util::isoToRu(r->getPlannedDate()));
    if (!r->getNote().empty()) os << row("Примечание", E(r->getNote()));
    os << R"html(</table><h3>Ход печати</h3><table width="100%" border="1" cellspacing="0" cellpadding="3">)html";
    os << row("Напечатано", std::format("{} из {} стр. ({} %)", r->getPrintedPages(),
                                      r->totalPages(), r->progressPercent()));
    os << R"html(</table><h3>Расходы</h3><table width="100%" border="1" cellspacing="0" cellpadding="3">)html";
    os << row("Смета", std::format("{} BYN", util::formatMoney(estimate)))
       << row("Затрачено на сегодня", std::format("{} BYN", util::formatMoney(spent)))
       << row("Дополнительные расходы", std::format("{} BYN", util::formatMoney(r->getExtraCosts())))
       << row("Остаток по смете", std::format("{} BYN", util::formatMoney(estimate - spent))) << "</table>";

    os << R"html(<h3>История заявки</h3><table width="100%" border="1" cellspacing="0" cellpadding="3">)html"
       << R"html(<tr><td style=")html" << kTh << R"html("><b>Дата</b></td><td style=")html" << kTh << R"html("><b>Статус</b></td><td style=")html"
       << kTh << R"html("><b>Сотрудник</b></td><td style=")html" << kTh << R"html("><b>Примечание</b></td></tr>)html";
    for (const auto& ev : r->getHistory())
        os << "<tr><td>" << util::isoToRu(ev.date) << "</td><td>" << E(toString(ev.status)) << "</td><td>"
           << E(employeeName(ev.employeeId)) << "</td><td>" << E(ev.note) << "</td></tr>";
    os << R"html(</table><p style="font-size:9pt; color:#555555;">Документ сформирован )html" << util::isoToRu(today) << " ("
       << E(preparedBy) << ").</p></body></html>";
    return os.str();
}

std::string PublishingHouseCatalog::buildStatisticsHtml(const std::string& today) const {
    const PublicationStatistics publicationStats = collectPublicationStatistics(repositories().publications);
    const ContractStatistics contractStats = collectContractStatistics(repositories().contracts);
    const PrintStatistics printStats = collectPrintStatistics(repositories().printRequests, repositories().printShops);
    const int printBooks = publicationStats.printBooks;
    const int eBooks = publicationStats.eBooks;
    const auto& contractsByStatus = contractStats.countsByStatus;
    const double royaltySum = contractStats.royaltySum;
    const int signedBoth = contractStats.signedByBoth;
    const auto& requestsByStatus = printStats.countsByStatus;
    const long long copies = printStats.copies;
    const long long printed = printStats.printedPages;
    const long long totalPages = printStats.totalPages;
    const double estimateSum = printStats.estimateSum;
    const double spentSum = printStats.spentSum;
    const auto& byShop = printStats.byShop;

    auto table = [](const std::string& caption, const std::string& rows) {
        return std::format(
            R"html(<h3 style="color:#7A1F2B;">{}</h3><table border="0" cellspacing="0" cellpadding="5" style="border:1px solid #D9CBB3;" width="560">{}</table>)html",
            caption, rows);
    };
    auto line = [](const std::string& label, const std::string& value) {
        return std::format(
            R"html(<tr><td style="border-bottom:1px solid #E4D8C2;">{}</td><td align="right" style="border-bottom:1px solid #E4D8C2;"><b>{}</b></td></tr>)html",
            label, value);
    };

    std::string general = line("Авторов", std::to_string(repositories().authors.size())) +
                          line("Сотрудников", std::to_string(repositories().employees.size())) +
                          line("Жанров в справочнике", std::to_string(repositories().genres.size())) +
                          line("Изданий (печатных / электронных)", std::format("{} / {}", printBooks, eBooks)) +
                          line("Типографий", std::to_string(repositories().printShops.size()));
    std::string contracts = line("Всего договоров", std::to_string(repositories().contracts.size()));
    for (int s = 0; s <= 4; ++s)
        contracts += line(toString(static_cast<ContractStatus>(s)), std::to_string(statisticCount(contractsByStatus, s)));
    contracts += line("Подписаны обеими сторонами", std::to_string(signedBoth));
    contracts += line("Среднее роялти", repositories().contracts.size() == 0 ? "–" :
                        std::format("{} %", util::formatMoney(royaltySum / repositories().contracts.size())));

    std::string prints = line("Всего заявок", std::to_string(repositories().printRequests.size()));
    for (int s = 0; s <= 6; ++s)
        prints += line(toString(static_cast<PrintStatus>(s)), std::to_string(statisticCount(requestsByStatus, s)));
    prints += line("Тираж по активным и завершённым заявкам", std::format("{} экз.", copies));
    prints += line("Напечатано страниц", std::format("{} из {}", printed, totalPages));
    prints += line("Смета по заявкам", std::format("{} BYN", util::formatMoney(estimateSum)));
    prints += line("Затрачено на печать", std::format("{} BYN", util::formatMoney(spentSum)));

    std::string shops;
    for (const auto& [id, data] : byShop)
        shops += line(E(repositories().printShops.findById(id)->getName()),
                      std::format("{} заявок, {} BYN", data.first, util::formatMoney(data.second)));
    if (shops.empty()) shops = line("Заявок пока нет", "–");

                                            
    long long stockAvailable = 0;
    long long stockReserved = 0;
    long long stockShipped = 0;
    const auto catalogIds = catalogPublicationIds();
    for (int pid : catalogIds) {
        const StockInfo info = stockInfo(pid);
        stockAvailable += info.available();
        stockReserved += info.reserved;
        stockShipped += info.shipped;
    }
    double revenue = 0;
    int activeOrders = 0;
    for (const auto& o : repositories().catalogOrders) {
        if (o->getStatus() == OrderStatus::Paid || o->getStatus() == OrderStatus::Shipped) revenue += o->total();
        if (o->getStatus() == OrderStatus::New || o->getStatus() == OrderStatus::Paid) ++activeOrders;
    }
    std::string catalog = line("Изданий в каталоге", std::to_string(catalogIds.size())) +
                          line("Свободно на складе, экз.", std::to_string(stockAvailable)) +
                          line("Зарезервировано под заказы, экз.", std::to_string(stockReserved)) +
                          line("Выдано покупателям, экз.", std::to_string(stockShipped)) +
                          line("Заказов в работе", std::to_string(activeOrders)) +
                          line("Выручка по оплаченным и выданным заказам", std::format("{} BYN", util::formatMoney(revenue)));

    return std::format(
        R"html(<html><body style="font-size:13px;"><h2 style="color:#7A1F2B;">Сводка на {}</h2>{}{}{}{}{}</body></html>)html",
        util::isoToRu(today), table("Общие данные", general), table("Договоры", contracts),
        table("Заявки на печать", prints), table("Каталог и заказы", catalog),
        table("Расходы по типографиям", shops));
}

void PublishingHouseCatalog::appendContractNotifications(const std::string& today, int days,
                                                   std::string& expiring, std::string& stale,
                                                   std::string& unsignedContracts) const {
    using enum ContractStatus;
    for (const auto& contract : repositories().contracts) {
        const long daysLeft = util::daysBetween(today, contract->getExpiryDate());
        const bool isOpen = contract->getStatus() == Signed ||
                            contract->getStatus() == Active ||
                            contract->getStatus() == Draft;
        const std::string name = std::format("№{} «{}» ({})", contract->getId(),
                                              contract->getPublication()->getTitle(),
                                              contract->getAuthor()->getFullName());
        if (isOpen && daysLeft >= 0 && daysLeft <= days) {
            expiring += std::format("  • Договор {} истекает {}, осталось {} дн.\n", name,
                                    util::isoToRu(contract->getExpiryDate()), daysLeft);
        }
        if (isOpen && daysLeft < 0) {
            stale += std::format("  • Договор {} истёк {}, но статус «{}»\n", name,
                                 util::isoToRu(contract->getExpiryDate()), toString(contract->getStatus()));
        }
        const bool needsSignature = contract->getStatus() == Signed ||
                                    contract->getStatus() == Active;
        if (needsSignature && daysLeft >= 0 &&
            (!contract->hasAuthorSignature() || !contract->hasEmployeeSignature())) {
            unsignedContracts = std::format("{}{}№{}", unsignedContracts,
                                             unsignedContracts.empty() ? "" : ", ",
                                             contract->getId());
        }
    }
}

void PublishingHouseCatalog::appendOverduePrintNotifications(std::string_view today,
                                                       std::string& overdue) const {
    for (const auto& request : repositories().printRequests) {
        if (!request->isActive() || request->getPlannedDate() >= today) {
            continue;
        }
        overdue += std::format("  • Заявка на печать №{} «{}»: плановая дата {} прошла (статус: {})\n",
                                request->getId(), repositories().publications.findById(request->getPublicationId())->getTitle(),
                                util::isoToRu(request->getPlannedDate()), toString(request->getStatus()));
    }
}

void PublishingHouseCatalog::appendLowStockNotifications(std::string& lowStock) const {
    for (int publicationId : catalogPublicationIds()) {
        const StockInfo info = stockInfo(publicationId);
        const CatalogItem item = catalogItem(publicationId);
        if (info.received <= 0 || info.available() >= item.getMinStock()) {
            continue;
        }
        lowStock += std::format("  • «{}»: доступно {} экз. (порог {})\n",
                                    repositories().publications.findById(publicationId)->getTitle(), info.available(),
                                    item.getMinStock());
    }
}

namespace {
void appendNotificationSection(std::string& text, const std::string& title,
                               const std::string& content) {
    if (!content.empty()) {
        text += std::format("{}{}\n", title, content);
    }
}
}

std::string PublishingHouseCatalog::buildNotifications(const std::string& today, int days) const {
    std::string expiring;
    std::string stale;
    std::string overdue;
    std::string unsignedContracts;
    std::string lowStock;

    appendContractNotifications(today, days, expiring, stale, unsignedContracts);
    appendOverduePrintNotifications(today, overdue);
    appendLowStockNotifications(lowStock);

    std::string text;
    appendNotificationSection(text, "Просроченные заявки на печать:\n", overdue);
    appendNotificationSection(text, "Заканчиваются экземпляры в каталоге:\n", lowStock);
    appendNotificationSection(text, "Договоры с истёкшим сроком:\n", stale);
    appendNotificationSection(text,
                              std::format("Скоро истекают договоры (ближайшие {} дн.):\n", days),
                              expiring);
    appendNotificationSection(text, "Действующие договоры без подписи одной из сторон: ",
                              unsignedContracts);
    while (!text.empty() && text.back() == '\n') {
        text.pop_back();
    }
    return text;
}
