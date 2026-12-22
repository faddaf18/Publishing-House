#include "core/headers/PublishingHouse.h"
#include <utility>
#include <algorithm>
#include <sstream>
#include <format>
#include "core/headers/EBook.h"
#include "core/headers/FileStorage.h"
#include "core/headers/PrintBook.h"
#include "core/headers/Utils.h"
#include "core/headers/Logger.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/InvalidInputException.h"
#include "core/headers/exceptions/ContractExpiredException.h"

void PublishingHousePeople::addAuthor(const Author& author) {
    auto created = std::make_shared<Author>(repositories().authors.nextId(), "", "", "", "", "");
    const int authorId = created->getId();
    created->setName(author.getLastName(), author.getFirstName(), author.getMiddleName());
    created->setContacts(author.getEmail(), author.getPhone());
    repositories().authors.add(std::move(created));
    Logger::info("AUTHOR", std::format("Добавлен автор id={}", authorId));
}

void PublishingHouseEditorial::validatePublication(const PublicationPtr& publication) const {
    if (!publication) throw InvalidInputException("издание");
    if (!util::isValidTitle(publication->getTitle())) throw InvalidInputException("название");
    repositories().authors.findById(publication->getAuthorId());                               
                                                                                       
                                                                                       
    if (auto pb = std::dynamic_pointer_cast<PrintBook>(publication)) {
        const bool draft = pb->getPageCount() == 0 && pb->getPrintRun() == 0;
        if (!util::isValidName(publication->getGenre()) || !genreExists(publication->getGenre()))
            throw InvalidInputException("жанр (добавьте жанр в справочник)");
        if (publication->getYear() < 1450 || publication->getYear() > 2100)
            throw InvalidInputException("год издания");
        if (draft) return;                                                                  
        if (pb->getPageCount() <= 0) throw InvalidInputException("число страниц");
        if (pb->getPrintRun() <= 0) throw InvalidInputException("тираж");
    } else if (auto eb = std::dynamic_pointer_cast<EBook>(publication)) {
        if (!util::isValidName(publication->getGenre()) || !genreExists(publication->getGenre()))
            throw InvalidInputException("жанр (выберите жанр из справочника)");
        if (publication->getYear() < 1450 || publication->getYear() > 2100)
            throw InvalidInputException("год издания");
        if (eb->getFileSizeMb() <= 0) throw InvalidInputException("размер файла");
    }
}

void PublishingHouseEditorial::addPublication(PublicationPtr publication) {
    validatePublication(publication);
    publication->setId(repositories().publications.nextId());
    const int publicationId = publication->getId();
    repositories().publications.add(std::move(publication));
    Logger::info("PUBLICATION", std::format("Добавлено издание id={}", publicationId));
}

std::string PublishingHouseEditorial::updatePublication(int id, const PublicationPtr& data) {
    auto existing = repositories().publications.findById(id);
    validatePublication(data);
    const AuthorPtr newAuthor = repositories().authors.findById(data->getAuthorId());

                                                                          
    PublicationPtr updated;
    if (auto book = std::dynamic_pointer_cast<PrintBook>(data)) {
        updated = std::make_shared<PrintBook>(PrintBookData{id, book->getTitle(), book->getGenre(), book->getYear(),
                                                          book->getAuthorId(), book->getPageCount(), book->getCoverType(),
                                                          book->getPrintRun()});
    } else {
        auto ebook = std::dynamic_pointer_cast<EBook>(data);
        updated = std::make_shared<EBook>(id, ebook->getTitle(), ebook->getGenre(), ebook->getYear(),
                                          ebook->getAuthorId(), ebook->getFileSizeMb(), ebook->getFormat());
    }
    const bool authorChanged = data->getAuthorId() != existing->getAuthorId();
    repositories().publications.replaceById(id, updated);

                                                                                          
                                                                            
    int contractsUpdated = 0;
    for (const auto& c : repositories().contracts) {
        if (c->getPublication()->getId() != id) continue;
        c->setTerms(authorChanged ? newAuthor.get() : c->getAuthor(), updated.get(), c->getRoyaltyPercent(),
                    c->getSignDate(), c->getExpiryDate());
        ++contractsUpdated;
    }
                                                                                  
    int requestsUpdated = 0;
    if (auto book = std::dynamic_pointer_cast<PrintBook>(updated)) {
        for (const auto& r : repositories().printRequests) {
            if (r->getPublicationId() != id) continue;
            if ((r->getStatus() == PrintStatus::New || r->getStatus() == PrintStatus::Approved) &&
                r->getPagesPerCopy() != book->getPageCount()) {
                r->setPagesPerCopy(book->getPageCount());
                ++requestsUpdated;
            }
        }
    }
    std::string note;
    if (authorChanged && contractsUpdated > 0)
        note += std::format("Договоры переоформлены на нового автора: {}. ", contractsUpdated);
    if (requestsUpdated > 0)
        note += std::format("Число страниц обновлено в заявках на печать: {}. ", requestsUpdated);
    Logger::info("PUBLICATION", std::format("Изменено издание id={}", id));
    return note;
}

void PublishingHouseEditorial::removePublication(int id) {
    removePublicationRecords(id);
    Logger::info("PUBLICATION", std::format("Удалено издание id={}", id));
}

PublicationPtr PublishingHouseEditorial::findPublication(int id) const {
    return repositories().publications.findById(id);
}

std::pair<AuthorPtr, PublicationPtr> PublishingHouseEditorial::checkTerms(
    int authorId, int publicationId, double royaltyPercent, std::string_view signDate,
    std::string_view expiryDate) const {
    auto author = repositories().authors.findById(authorId);
    auto publication = repositories().publications.findById(publicationId);
    if (publication->getAuthorId() != authorId)
        throw PublishingException("Выбранный автор не является автором этого издания");
    if (royaltyPercent <= 0.0 || royaltyPercent > 100.0)
        throw InvalidInputException("процент роялти");
    if (signDate.empty()) throw InvalidInputException("дата подписания");
    if (expiryDate.empty() || expiryDate <= signDate)
        throw InvalidInputException("срок действия договора");
    return {author, publication};
}

Contract& PublishingHouseEditorial::signContract(int authorId, int publicationId, double royaltyPercent,
                                        std::string signDate, std::string expiryDate,
                                        int employeeId) {
    auto [author, publication] =
        checkTerms(authorId, publicationId, royaltyPercent, signDate, expiryDate);
    if (employeeId != 0) repositories().employees.findById(employeeId);                                   
    auto contract = std::make_shared<Contract>(repositories().contracts.nextId(), author.get(), publication.get(),
                                               royaltyPercent, std::move(signDate),
                                               std::move(expiryDate));
    contract->setStatus(ContractStatus::Signed);
    contract->setEmployeeId(employeeId);
    repositories().contracts.add(contract);
    Logger::info("CONTRACT", std::format("Создан договор id={}, employeeId={}",
                                          contract->getId(), employeeId));
    return *contract;
}

Contract& PublishingHouseEditorial::updateContract(int contractId, int authorId, int publicationId,
                                          double royaltyPercent, std::string signDate,
                                          std::string expiryDate) {
    auto contract = repositories().contracts.findById(contractId);
    auto [author, publication] =
        checkTerms(authorId, publicationId, royaltyPercent, signDate, expiryDate);
    contract->setTerms(author.get(), publication.get(), royaltyPercent, std::move(signDate),
                       std::move(expiryDate));
    Logger::info("CONTRACT", std::format("Изменён договор id={}", contractId));
    return *contract;
}

void PublishingHouseEditorial::removeContract(int contractId) {
    repositories().contracts.removeById(contractId);
    Logger::info("CONTRACT", std::format("Удалён договор id={}", contractId));
}

void PublishingHouseEditorial::changeContractStatus(int contractId, ContractStatus status) const {
    auto contract = repositories().contracts.findById(contractId);
    if (const bool reviving = status == ContractStatus::Signed || status == ContractStatus::Active;
        reviving && contract->isExpired(util::todayIso()))
        throw ContractExpiredException(contractId);
    contract->setStatus(status);
    Logger::info("CONTRACT", std::format("Изменён статус договора id={}: {}",
                                          contractId, toString(status)));
}

std::vector<PublicationPtr> PublishingHouseEditorial::searchByTitle(std::string_view text) const {
    std::string needle = util::toLowerUtf8(text);
    return repositories().publications.findIf([&needle](const Publication& p) {
        return util::contains(util::toLowerUtf8(p.getTitle()), needle);
    });
}

std::vector<PublicationPtr> PublishingHouseEditorial::filterByGenre(std::string_view genre) const {
    return repositories().publications.findIf([&genre](const Publication& p) { return p.getGenre() == genre; });
}

namespace {
template <typename T>
int three(const T& x, const T& y) {
    if (x < y) return -1;
    if (y < x) return 1;
    return 0;
}
}

void PublishingHouseEditorial::sortPublicationsByYear() { sortPublications(PublicationSortKey::Year, true); }

void PublishingHouseEditorial::sortPublications(PublicationSortKey key, bool ascending) {
    using enum PublicationSortKey;
    auto authorName = [this](int id) {
        if (!repositories().authors.containsId(id)) return std::string();
        return util::toLowerUtf8(repositories().authors.findById(id)->getFullName());
    };
    repositories().publications.sortBy([key, ascending, authorName](const PublicationPtr& a, const PublicationPtr& b) {
        int c = 0;
        switch (key) {
            case Id:    c = three(a->getId(), b->getId()); break;
            case Title:
                c = three(util::toLowerUtf8(a->getTitle()), util::toLowerUtf8(b->getTitle())); break;
            case Author:
                c = three(authorName(a->getAuthorId()), authorName(b->getAuthorId())); break;
            case Genre:
                c = three(util::toLowerUtf8(a->getGenre()), util::toLowerUtf8(b->getGenre())); break;
            case Year:  c = three(a->getYear(), b->getYear()); break;
            case Type:  c = three(a->typeName(), b->typeName()); break;
            case Cost:  c = three(a->calculateCost(), b->calculateCost()); break;
            case Days:  c = three(a->productionDays(), b->productionDays()); break;
        }
        if (c == 0) return a->getId() < b->getId();                               
        return ascending ? c < 0 : c > 0;
    });
}

void PublishingHouseEditorial::sortContracts(ContractSortKey key, bool ascending) {
    using enum ContractSortKey;
    repositories().contracts.sortBy([key, ascending](const ContractPtr& a, const ContractPtr& b) {
        int c = 0;
        switch (key) {
            case Id:         c = three(a->getId(), b->getId()); break;
            case AuthorName:
                c = three(util::toLowerUtf8(a->getAuthor()->getFullName()),
                          util::toLowerUtf8(b->getAuthor()->getFullName())); break;
            case PublicationTitle:
                c = three(util::toLowerUtf8(a->getPublication()->getTitle()),
                          util::toLowerUtf8(b->getPublication()->getTitle())); break;
            case Royalty:    c = three(a->getRoyaltyPercent(), b->getRoyaltyPercent()); break;
            case SignDate:   c = three(a->getSignDate(), b->getSignDate()); break;
            case ExpiryDate: c = three(a->getExpiryDate(), b->getExpiryDate()); break;
            case Status:
                c = three(util::toUnderlying(a->getStatus()), util::toUnderlying(b->getStatus())); break;
        }
        if (c == 0) return a->getId() < b->getId();
        return ascending ? c < 0 : c > 0;
    });
}

                                                                            
std::vector<AuthorPtr> PublishingHouseEditorial::searchAuthors(const std::string& text) const {
    std::vector<std::string> tokens;
    std::string current;
    for (char ch : util::toLowerUtf8(text)) {
        if (ch == ' ' || ch == '\t') {
            if (!current.empty()) tokens.push_back(std::move(current));
            current.clear();
        } else {
            current += ch;
        }
    }
    if (!current.empty()) tokens.push_back(std::move(current));

    return repositories().authors.findIf([&tokens](const Author& a) {
        const std::string full = util::toLowerUtf8(a.getFullName());
        return std::ranges::all_of(tokens, [&full](std::string_view token) {
            return util::contains(full, token);
        });
    });
}

double PublishingHouseEditorial::calculateRoyalty(int contractId, double revenue) const {
    auto contract = repositories().contracts.findById(contractId);
    if (contract->getStatus() == ContractStatus::Expired ||
        contract->isExpired(util::todayIso()))
        throw ContractExpiredException(contractId);
    if (revenue < 0) throw InvalidInputException("выручка");
    return contract->calculateRoyalty(revenue);
}

void PublishingHouse::loadSampleData() {
    repositories().contracts.clear();                                                                 
    repositories().catalogOrders.clear();
    repositories().catalogItems.clear();
    repositories().printRequests.clear();
    repositories().publications.clear();
    repositories().authors.clear();
    repositories().genres.clear();
    repositories().printShops.clear();
    ensureReferenceData();                                                                  

    addAuthor(Author(0, "Иванов", "Алексей", "Сергеевич", "ivanov@example.by", "+375 29 111-22-33"));
    addAuthor(Author(0, "Смирнова", "Елена", "Викторовна", "smirnova@example.by", "+375 33 222-33-44"));
    addAuthor(Author(0, "Кузнецов", "Дмитрий", "Андреевич", "kuznetsov@example.by", "+375 44 333-44-55"));

    addPublication(std::make_shared<PrintBook>(PrintBookData{0, "Тихий берег", "Роман", 2022, 1, 384,
                                                                          CoverType::Hard, 3000}));
    addPublication(std::make_shared<PrintBook>(PrintBookData{0, "Дорога к дому", "Проза", 2020, 1, 256,
                                                                          CoverType::Soft, 2000}));
    addPublication(std::make_shared<PrintBook>(PrintBookData{0, "Сказки северного леса", "Детская литература",
                                                                          2023, 2, 96, CoverType::Hard, 5000}));
    addPublication(std::make_shared<EBook>(0, "Город под дождём", "Детектив", 2024, 2, 3.2,
                                           EBookFormat::EPUB));
    addPublication(std::make_shared<EBook>(0, "Основы программирования на C++", "Учебник", 2021, 3,
                                           18.5, EBookFormat::PDF));

    const int e1 = employeeIdByLogin("ivanova");
    const int e2 = employeeIdByLogin("petrov");
    const int e3 = employeeIdByLogin("sidorova");
    signContract(1, 1, 12.0, "2022-02-01", "2030-02-01", e1);
    changeContractStatus(1, ContractStatus::Active);
    signContract(2, 3, 10.0, "2023-03-15", "2028-03-15", e2);                                  
    signContract(2, 4, 8.0, "2024-05-10", "2029-05-10", e1);
    changeContractStatus(3, ContractStatus::Active);
    signContract(3, 5, 15.0, "2021-09-01", "2023-09-01", e3);
    changeContractStatus(4, ContractStatus::Expired);                                   

                                                            
    createPrintRequest({1, 1, 3000, BindingType::Hardcover, PrintPriority::Normal, 0.0, "Основной тираж"}, e1,
                       "2026-11-10");
    changePrintStatus(1, PrintStatus::Approved, e2, "2026-11-12", "Макет утверждён");
    changePrintStatus(1, PrintStatus::Printing, e1, "2026-11-15", "Передано в печать");
    updatePrintProgress(1, 460800, e1, "2026-11-28");                                         

    createPrintRequest({3, 3, 5000, BindingType::Hardcover, PrintPriority::Urgent, 350.0,
                        "Срочный заказ к книжной ярмарке"}, e2, "2026-10-01");
    changePrintStatus(2, PrintStatus::Approved, e2, "2026-10-02");
    changePrintStatus(2, PrintStatus::Printing, e2, "2026-10-04");
    updatePrintProgress(2, 480000, e2, "2026-10-09");                                                     
    changePrintStatus(2, PrintStatus::Ready, e2, "2026-10-12", "Тираж упакован");

    createPrintRequest({2, 2, 2000, BindingType::Perfect, PrintPriority::Normal, 0.0, ""}, e1, "2026-11-25");

    createPrintRequest({2, 1, 500, BindingType::Spiral, PrintPriority::Normal, 0.0, "Пробный тираж"}, e3,
                       "2026-09-05");
    changePrintStatus(4, PrintStatus::Approved, e3, "2026-09-06");
    changePrintStatus(4, PrintStatus::Cancelled, e3, "2026-09-10", "Типография не успевает по срокам");

                                                                                         
    createPrintRequest({2, 2, 2000, BindingType::Perfect, PrintPriority::Normal, 0.0, "Первый тираж"}, e1,
                       "2026-08-01");
    changePrintStatus(5, PrintStatus::Approved, e1, "2026-08-02");
    changePrintStatus(5, PrintStatus::Printing, e1, "2026-08-04");
    updatePrintProgress(5, 512000, e1, "2026-08-12");                                                    
    changePrintStatus(5, PrintStatus::Ready, e1, "2026-08-16", "Тираж упакован");
    changePrintStatus(5, PrintStatus::Delivered, e1, "2026-08-18", "Принято на склад издательства");

                                                                    
    updateCatalogItem(2, 14.50, 100, "Семейная проза о возвращении домой и о том, как сохранить близких.");
    updateCatalogItem(3, 18.00, 200, "Сборник добрых сказок для детей младшего школьного возраста.");
    createOrder(2, "Книжный магазин «Лабиринт»", 300, e2, "2026-11-20");
    changeOrderStatus(1, OrderStatus::Paid);
    createOrder(2, "Библиотека имени Якуба Коласа", 150, e1, "2026-10-05");
    changeOrderStatus(2, OrderStatus::Paid);
    changeOrderStatus(2, OrderStatus::Shipped);
    createOrder(2, "Орлов Пётр Иванович", 5, e3, "2026-12-01");
}

void PublishingHouse::saveAll(const FileStorage& storage) const { storage.saveAll(*this); }
void PublishingHouse::loadAll(const FileStorage& storage) { storage.loadAll(*this); }
