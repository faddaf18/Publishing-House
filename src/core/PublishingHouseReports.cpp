#include <utility>
                                                                               
#include <algorithm>
#include <map>
#include <sstream>
#include "EBook.h"
#include "Exceptions.h"
#include "PrintBook.h"
#include "PublishingHouse.h"
#include "Utils.h"

namespace {
std::string E(const std::string& s) { return util::htmlEscape(s); }

const char* const kBodyStyle = "font-family:'Times New Roman',serif; font-size:12pt; color:#000000;";
const char* const kTh = "background-color:#EFE6D3; padding:4px;";

std::string row(const std::string& label, const std::string& value) {
    return "<tr><td width=\"38%\" style=\"padding:3px;\"><b>" + E(label) + "</b></td><td style=\"padding:3px;\">" +
           value + "</td></tr>";
}

std::string signatureCell(const std::string& title, const std::string& name, bool has, const char* image) {
    std::string html = "<td width=\"50%\" valign=\"top\"><b>" + E(title) + "</b><br>" + E(name) + "<br><br>";
    if (has) html += std::string("<img src=\"") + image + "\" width=\"200\" height=\"80\"><br>";
    else html += "<br><br>";
    html += "_______________________<br><span style=\"font-size:9pt;\">(подпись)</span></td>";
    return html;
}
}

std::string PublishingHouse::buildContractHtml(int contractId, const std::string& today,
                                               const std::string& preparedBy) const {
    auto c = contracts_.findById(contractId);
    const Author& a = *c->getAuthor();
    const Publication& p = *c->getPublication();
    std::string who = employeeName(c->getEmployeeId());
    std::string whoFull = who;
    if (c->getEmployeeId() != 0) {
        try { whoFull = who + ", " + employees_.findById(c->getEmployeeId())->getPosition(); }
        catch (const ObjectNotFoundException&) {}
    }
    const long total = util::daysBetween(c->getSignDate(), c->getExpiryDate());

    std::ostringstream os;
    os << "<html><body style=\"" << kBodyStyle << "\">";
    os << "<h2 align=\"center\">АВТОРСКИЙ ДОГОВОР № " << c->getId() << "</h2>";
    os << "<table width=\"100%\" border=\"0\"><tr><td>г. Минск</td><td align=\"right\">"
       << util::isoToRu(c->getSignDate()) << "</td></tr></table><br>";
    os << "<p align=\"justify\">Книжное издательство (далее – Издательство) в лице " << E(whoFull)
       << ", с одной стороны, и " << E(a.getFullName())
       << " (далее – Автор), с другой стороны, заключили настоящий договор о нижеследующем.</p>";

    os << "<h3>1. Предмет договора</h3>";
    os << "<p align=\"justify\">Автор передаёт Издательству право на издание произведения «" << E(p.getTitle())
       << "» (жанр: " << E(p.getGenre()) << ", год: " << p.getYear() << "), а Издательство обязуется выпустить его в форме ";
    const bool isPrint = dynamic_cast<const PrintBook*>(&p) != nullptr;
    os << (isPrint ? "печатной книги" : "электронной книги") << ".</p>";

    os << "<h3>2. Параметры издания</h3><table width=\"100%\" border=\"1\" cellspacing=\"0\" cellpadding=\"3\">";
    if (auto pb = dynamic_cast<const PrintBook*>(&p)) {
        os << row("Тип издания", "печатная книга") << row("Объём", std::to_string(pb->getPageCount()) + " стр.")
           << row("Обложка", E(toString(pb->getCoverType()))) << row("Тираж", std::to_string(pb->getPrintRun()) + " экз.");
    } else if (auto eb = dynamic_cast<const EBook*>(&p)) {
        os << row("Тип издания", "электронная книга") << row("Формат файла", E(toString(eb->getFormat())))
           << row("Размер файла", util::formatMoney(eb->getFileSizeMb()) + " МБ");
    }
    os << row("Себестоимость выпуска", util::formatMoney(p.calculateCost()) + " BYN")
       << row("Срок производства", std::to_string(p.productionDays()) + " дн.") << "</table>";

    os << "<h3>3. Вознаграждение Автора</h3>";
    os << "<p align=\"justify\">Издательство выплачивает Автору роялти в размере " << util::formatMoney(c->getRoyaltyPercent())
       << " % от выручки от продаж издания. С каждых 1 000,00 BYN выручки Автор получает "
       << util::formatMoney(c->calculateRoyalty(1000.0)) << " BYN; например, при выручке 10 000,00 BYN гонорар составит "
       << util::formatMoney(c->calculateRoyalty(10000.0)) << " BYN.</p>";

    os << "<h3>4. Срок действия</h3>";
    os << "<p align=\"justify\">Договор вступает в силу " << util::isoToRu(c->getSignDate()) << " и действует до "
       << util::isoToRu(c->getExpiryDate()) << " (всего " << total << " дн.). Текущий статус договора: "
       << E(toString(c->getStatus())) << ".</p>";

    os << "<h3>5. Заключительные положения</h3>";
    os << "<p align=\"justify\">Договор составлен в двух экземплярах, имеющих одинаковую силу, по одному для каждой из сторон. "
          "Изменения и дополнения действительны, если они оформлены письменно и подписаны обеими сторонами.</p>";

    os << "<h3>6. Реквизиты сторон</h3><table width=\"100%\" border=\"0\" cellpadding=\"3\"><tr>"
       << "<td width=\"50%\" valign=\"top\"><b>Издательство</b><br>" << E(whoFull) << "</td>"
       << "<td width=\"50%\" valign=\"top\"><b>Автор</b><br>" << E(a.getFullName()) << "<br>Email: "
       << (a.getEmail().empty() ? "не указан" : E(a.getEmail())) << "<br>Телефон: "
       << (a.getPhone().empty() ? "не указан" : E(a.getPhone())) << "</td></tr></table><br>";

    os << "<h3>Подписи сторон</h3><table width=\"100%\" border=\"0\" cellpadding=\"4\"><tr>"
       << signatureCell("Издательство", who, c->hasEmployeeSignature(), "sig_employee")
       << signatureCell("Автор", a.getFullName(), c->hasAuthorSignature(), "sig_author") << "</tr></table>";

    os << "<p style=\"font-size:9pt; color:#555555;\">Документ сформирован " << util::isoToRu(today) << " ("
       << E(preparedBy) << ").</p></body></html>";
    return os.str();
}

std::string PublishingHouse::buildPrintOrderHtml(int requestId, const std::string& today,
                                                 const std::string& preparedBy) const {
    auto r = printRequests_.findById(requestId);
    auto pub = publications_.findById(r->getPublicationId());
    auto shop = printShops_.findById(r->getShopId());
    const double estimate = r->estimate(*shop), spent = r->spent(*shop);

    std::ostringstream os;
    os << "<html><body style=\"" << kBodyStyle << "\">";
    os << "<h2 align=\"center\">НАРЯД-ЗАКАЗ НА ПЕЧАТЬ № " << r->getId() << "</h2>";
    os << "<p align=\"center\">Статус: <b>" << E(toString(r->getStatus())) << "</b></p>";
    os << "<table width=\"100%\" border=\"1\" cellspacing=\"0\" cellpadding=\"3\">";
    os << row("Издание", "«" + E(pub->getTitle()) + "»")
       << row("Автор", E(authors_.findById(pub->getAuthorId())->getFullName()))
       << row("Тираж", std::to_string(r->getCopies()) + " экз.")
       << row("Страниц в книге", std::to_string(r->getPagesPerCopy()))
       << row("Всего страниц тиража", std::to_string(r->totalPages()))
       << row("Тип переплёта", E(toString(r->getBinding())))
       << row("Срочность", E(toString(r->getPriority())))
       << row("Типография", E(shop->getName()) + ", " + E(shop->getCity()) + ", " + E(shop->getAddress()))
       << row("Создана", util::isoToRu(r->getCreatedDate()) + " (" + E(employeeName(r->getEmployeeId())) + ")")
       << row("Плановая дата готовности", util::isoToRu(r->getPlannedDate()));
    if (!r->getNote().empty()) os << row("Примечание", E(r->getNote()));
    os << "</table><h3>Ход печати</h3><table width=\"100%\" border=\"1\" cellspacing=\"0\" cellpadding=\"3\">";
    os << row("Напечатано", std::to_string(r->getPrintedPages()) + " из " + std::to_string(r->totalPages()) +
                                 " стр. (" + std::to_string(r->progressPercent()) + " %)");
    os << "</table><h3>Расходы</h3><table width=\"100%\" border=\"1\" cellspacing=\"0\" cellpadding=\"3\">";
    os << row("Смета", util::formatMoney(estimate) + " BYN")
       << row("Затрачено на сегодня", util::formatMoney(spent) + " BYN")
       << row("Дополнительные расходы", util::formatMoney(r->getExtraCosts()) + " BYN")
       << row("Остаток по смете", util::formatMoney(estimate - spent) + " BYN") << "</table>";

    os << "<h3>История заявки</h3><table width=\"100%\" border=\"1\" cellspacing=\"0\" cellpadding=\"3\">"
       << "<tr><td style=\"" << kTh << "\"><b>Дата</b></td><td style=\"" << kTh << "\"><b>Статус</b></td><td style=\""
       << kTh << "\"><b>Сотрудник</b></td><td style=\"" << kTh << "\"><b>Примечание</b></td></tr>";
    for (const auto& ev : r->getHistory())
        os << "<tr><td>" << util::isoToRu(ev.date) << "</td><td>" << E(toString(ev.status)) << "</td><td>"
           << E(employeeName(ev.employeeId)) << "</td><td>" << E(ev.note) << "</td></tr>";
    os << "</table><p style=\"font-size:9pt; color:#555555;\">Документ сформирован " << util::isoToRu(today) << " ("
       << E(preparedBy) << ").</p></body></html>";
    return os.str();
}

std::string PublishingHouse::buildStatisticsHtml(const std::string& today) const {
    int printBooks = 0, eBooks = 0;
    for (const auto& p : publications_) (dynamic_cast<const PrintBook*>(p.get()) ? printBooks : eBooks)++;
    std::map<int, int> contractsByStatus;
    double royaltySum = 0;
    int signedBoth = 0;
    for (const auto& c : contracts_) {
        ++contractsByStatus[static_cast<int>(c->getStatus())];
        royaltySum += c->getRoyaltyPercent();
        if (c->hasAuthorSignature() && c->hasEmployeeSignature()) ++signedBoth;
    }
    std::map<int, int> requestsByStatus;
    long long copies = 0, printed = 0, totalPages = 0;
    double estimateSum = 0, spentSum = 0;
    std::map<int, std::pair<int, double>> byShop;                                       
    for (const auto& r : printRequests_) {
        ++requestsByStatus[static_cast<int>(r->getStatus())];
        auto shop = printShops_.findById(r->getShopId());
        const double sp = r->spent(*shop);
        if (r->getStatus() != PrintStatus::Cancelled) {
            copies += r->getCopies();
            totalPages += r->totalPages();
            estimateSum += r->estimate(*shop);
        }
        printed += r->getPrintedPages();
        spentSum += sp;
        byShop[shop->getId()].first++;
        byShop[shop->getId()].second += sp;
    }

    auto table = [](const std::string& caption, const std::string& rows) {
        return "<h3 style=\"color:#7A1F2B;\">" + caption + "</h3><table border=\"0\" cellspacing=\"0\" cellpadding=\"5\" "
               "style=\"border:1px solid #D9CBB3;\" width=\"560\">" + rows + "</table>";
    };
    auto line = [](const std::string& label, const std::string& value) {
        return "<tr><td style=\"border-bottom:1px solid #E4D8C2;\">" + label + "</td><td align=\"right\" "
               "style=\"border-bottom:1px solid #E4D8C2;\"><b>" + value + "</b></td></tr>";
    };

    std::string general = line("Авторов", std::to_string(authors_.size())) +
                          line("Сотрудников", std::to_string(employees_.size())) +
                          line("Жанров в справочнике", std::to_string(genres_.size())) +
                          line("Изданий (печатных / электронных)", std::to_string(printBooks) + " / " + std::to_string(eBooks)) +
                          line("Типографий", std::to_string(printShops_.size()));
    std::string contracts = line("Всего договоров", std::to_string(contracts_.size()));
    for (int s = 0; s <= 4; ++s)
        contracts += line(toString(static_cast<ContractStatus>(s)), std::to_string(contractsByStatus[s]));
    contracts += line("Подписаны обеими сторонами", std::to_string(signedBoth));
    contracts += line("Среднее роялти", contracts_.size() ? util::formatMoney(royaltySum / contracts_.size()) + " %" : "–");

    std::string prints = line("Всего заявок", std::to_string(printRequests_.size()));
    for (int s = 0; s <= 6; ++s)
        prints += line(toString(static_cast<PrintStatus>(s)), std::to_string(requestsByStatus[s]));
    prints += line("Тираж по активным и завершённым заявкам", std::to_string(copies) + " экз.");
    prints += line("Напечатано страниц", std::to_string(printed) + " из " + std::to_string(totalPages));
    prints += line("Смета по заявкам", util::formatMoney(estimateSum) + " BYN");
    prints += line("Затрачено на печать", util::formatMoney(spentSum) + " BYN");

    std::string shops;
    for (const auto& [id, data] : byShop)
        shops += line(E(printShops_.findById(id)->getName()),
                      std::to_string(data.first) + " заявок, " + util::formatMoney(data.second) + " BYN");
    if (shops.empty()) shops = line("Заявок пока нет", "–");

                                            
    long long stockAvailable = 0, stockReserved = 0, stockShipped = 0;
    const auto catalogIds = catalogPublicationIds();
    for (int pid : catalogIds) {
        const StockInfo info = stockInfo(pid);
        stockAvailable += info.available();
        stockReserved += info.reserved;
        stockShipped += info.shipped;
    }
    double revenue = 0;
    int activeOrders = 0;
    for (const auto& o : catalogOrders_) {
        if (o->getStatus() == OrderStatus::Paid || o->getStatus() == OrderStatus::Shipped) revenue += o->total();
        if (o->getStatus() == OrderStatus::New || o->getStatus() == OrderStatus::Paid) ++activeOrders;
    }
    std::string catalog = line("Изданий в каталоге", std::to_string(catalogIds.size())) +
                          line("Свободно на складе, экз.", std::to_string(stockAvailable)) +
                          line("Зарезервировано под заказы, экз.", std::to_string(stockReserved)) +
                          line("Выдано покупателям, экз.", std::to_string(stockShipped)) +
                          line("Заказов в работе", std::to_string(activeOrders)) +
                          line("Выручка по оплаченным и выданным заказам", util::formatMoney(revenue) + " BYN");

    return "<html><body style=\"font-size:13px;\"><h2 style=\"color:#7A1F2B;\">Сводка на " + util::isoToRu(today) + "</h2>" +
           table("Общие данные", general) + table("Договоры", contracts) + table("Заявки на печать", prints) +
           table("Каталог и заказы", catalog) + table("Расходы по типографиям", shops) + "</body></html>";
}

void PublishingHouse::appendContractNotifications(const std::string& today, int days,
                                                   std::string& expiring, std::string& stale,
                                                   std::string& unsignedContracts) const {
    for (const auto& contract : contracts_) {
        const long daysLeft = util::daysBetween(today, contract->getExpiryDate());
        const bool isOpen = contract->getStatus() == ContractStatus::Signed ||
                            contract->getStatus() == ContractStatus::Active ||
                            contract->getStatus() == ContractStatus::Draft;
        const std::string name = "№" + std::to_string(contract->getId()) + " «" +
                                 contract->getPublication()->getTitle() + "» (" +
                                 contract->getAuthor()->getFullName() + ")";
        if (isOpen && daysLeft >= 0 && daysLeft <= days) {
            expiring += "  • Договор " + name + " истекает " +
                        util::isoToRu(contract->getExpiryDate()) + ", осталось " +
                        std::to_string(daysLeft) + " дн.\n";
        }
        if (isOpen && daysLeft < 0) {
            stale += "  • Договор " + name + " истёк " +
                     util::isoToRu(contract->getExpiryDate()) + ", но статус «" +
                     toString(contract->getStatus()) + "»\n";
        }
        const bool needsSignature = contract->getStatus() == ContractStatus::Signed ||
                                    contract->getStatus() == ContractStatus::Active;
        if (needsSignature && daysLeft >= 0 &&
            (!contract->hasAuthorSignature() || !contract->hasEmployeeSignature())) {
            unsignedContracts += (unsignedContracts.empty() ? "" : ", ") +
                                 std::string("№") + std::to_string(contract->getId());
        }
    }
}

void PublishingHouse::appendOverduePrintNotifications(const std::string& today,
                                                       std::string& overdue) const {
    for (const auto& request : printRequests_) {
        if (!request->isActive() || request->getPlannedDate() >= today) {
            continue;
        }
        overdue += "  • Заявка на печать №" + std::to_string(request->getId()) + " «" +
                   publications_.findById(request->getPublicationId())->getTitle() +
                   "»: плановая дата " + util::isoToRu(request->getPlannedDate()) +
                   " прошла (статус: " + toString(request->getStatus()) + ")\n";
    }
}

void PublishingHouse::appendLowStockNotifications(std::string& lowStock) const {
    for (int publicationId : catalogPublicationIds()) {
        const StockInfo info = stockInfo(publicationId);
        const CatalogItem item = catalogItem(publicationId);
        if (info.received <= 0 || info.available() >= item.getMinStock()) {
            continue;
        }
        lowStock += "  • «" + publications_.findById(publicationId)->getTitle() + "»: доступно " +
                    std::to_string(info.available()) + " экз. (порог " +
                    std::to_string(item.getMinStock()) + ")\n";
    }
}

namespace {
void appendNotificationSection(std::string& text, const std::string& title,
                               const std::string& content) {
    if (!content.empty()) {
        text += title + content + "\n";
    }
}
}

std::string PublishingHouse::buildNotifications(const std::string& today, int days) const {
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
                              "Скоро истекают договоры (ближайшие " + std::to_string(days) + " дн.):\n",
                              expiring);
    appendNotificationSection(text, "Действующие договоры без подписи одной из сторон: ",
                              unsignedContracts);
    while (!text.empty() && text.back() == '\n') {
        text.pop_back();
    }
    return text;
}
