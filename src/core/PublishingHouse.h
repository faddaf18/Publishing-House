#pragma once
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "Author.h"
#include "CatalogItem.h"
#include "CatalogOrder.h"
#include "Contract.h"
#include "Employee.h"
#include "Genre.h"
#include "PrintRequest.h"
#include "PrintShop.h"
#include "Publication.h"
#include "Repository.h"

class FileStorage;

struct PrintRequestCreation {
    int publicationId = 0;
    int shopId = 0;
    long long copies = 1;
    BindingType binding = BindingType::Perfect;
    PrintPriority priority = PrintPriority::Normal;
    double extraCosts = 0;
    std::string note;
};

struct PrintRequestUpdate {
    int shopId = 0;
    long long copies = 1;
    BindingType binding = BindingType::Perfect;
    PrintPriority priority = PrintPriority::Normal;
    double extraCosts = 0;
    std::string note;
};

struct StockInfo {
    long long printed = 0;
    long long inTransit = 0;
    long long received = 0;
    long long reserved = 0;
    long long shipped = 0;
    long long available() const { return received - reserved - shipped; }
};

enum class PublicationSortKey { Id, Title, Author, Genre, Year, Type, Cost, Days };
enum class PrintSortKey { Id, Publication, Status, Planned, Progress, Estimate, Spent };
enum class ContractSortKey { Id, AuthorName, PublicationTitle, Royalty, SignDate, ExpiryDate, Status };

class PublishingHouseState {
protected:
    Repository<Author> authors_;
    Repository<Publication> publications_;
    Repository<Contract> contracts_;
    Repository<Genre> genres_;
    Repository<Employee> employees_;
    Repository<PrintShop> printShops_;
    Repository<PrintRequest> printRequests_;
    Repository<CatalogItem> catalogItems_;
    Repository<CatalogOrder> catalogOrders_;

    void removePublicationRecords(int id) {
        publications_.findById(id);
        std::vector<int> contractIds;
        for (const auto& contract : contracts_) {
            if (contract->getPublication()->getId() == id) contractIds.push_back(contract->getId());
        }
        for (const int contractId : contractIds) contracts_.removeById(contractId);

        std::vector<int> requestIds;
        for (const auto& request : printRequests_) {
            if (request->getPublicationId() == id) requestIds.push_back(request->getId());
        }
        for (const int requestId : requestIds) printRequests_.removeById(requestId);

        std::vector<int> orderIds;
        for (const auto& order : catalogOrders_) {
            if (order->getPublicationId() == id) orderIds.push_back(order->getId());
        }
        for (const int orderId : orderIds) catalogOrders_.removeById(orderId);

        if (catalogItems_.containsId(id)) catalogItems_.removeById(id);
        publications_.removeById(id);
    }

    friend class FileStorage;

public:
    const Repository<Author>& authors() const { return authors_; }
    const Repository<Publication>& publications() const { return publications_; }
    const Repository<Contract>& contracts() const { return contracts_; }
    const Repository<Genre>& genres() const { return genres_; }
    const Repository<Employee>& employees() const { return employees_; }
    const Repository<PrintShop>& printShops() const { return printShops_; }
    const Repository<PrintRequest>& printRequests() const { return printRequests_; }
    const Repository<CatalogItem>& catalogItems() const { return catalogItems_; }
    const Repository<CatalogOrder>& catalogOrders() const { return catalogOrders_; }
};

class PublishingHousePeople : public PublishingHouseState {
protected:
    std::string employeeName(int employeeId) const;

public:
    void addAuthor(const Author& author);
    void updateAuthor(int id, const Author& data) const;
    void removeAuthor(int id);
    std::pair<int, int> authorDependencies(int authorId) const;

    void addGenre(const std::string& name);
    void renameGenre(int id, const std::string& newName) const;
    void removeGenre(int id);
    int genreUsage(std::string_view genre) const;
    bool genreExists(std::string_view name) const;

    EmployeePtr authenticate(const std::string& login, const std::string& password) const;
    EmployeePtr registerEmployee(const std::string& lastName, const std::string& firstName,
                                 const std::string& middleName, const std::string& position,
                                 const std::string& login, const std::string& password);
    static const std::vector<std::string>& positions();
    void assignEmployeePosition(int employeeId, const std::string& position) const;
    int employeeIdByLogin(const std::string& login) const;
    std::vector<ContractPtr> contractsOfEmployee(int employeeId) const;
    void ensureReferenceData();
};

class PublishingHouseEditorial : public PublishingHousePeople {
protected:
    void validatePublication(const PublicationPtr& publication) const;
    std::pair<AuthorPtr, PublicationPtr> checkTerms(int authorId, int publicationId,
                                                    double royaltyPercent,
                                                    std::string_view signDate,
                                                    std::string_view expiryDate) const;

public:
    void addPublication(PublicationPtr publication);
    std::string updatePublication(int id, const PublicationPtr& data);
    void removePublication(int id);
    PublicationPtr findPublication(int id) const;

    Contract& signContract(int authorId, int publicationId, double royaltyPercent,
                           std::string signDate, std::string expiryDate, int employeeId = 0);
    Contract& updateContract(int contractId, int authorId, int publicationId,
                             double royaltyPercent, std::string signDate,
                             std::string expiryDate);
    void removeContract(int contractId);
    void changeContractStatus(int contractId, ContractStatus status) const;
    void setContractSignatures(int contractId, std::string authorPng, std::string employeePng) const;

    std::vector<PublicationPtr> searchByTitle(std::string_view text) const;
    std::vector<PublicationPtr> filterByGenre(std::string_view genre) const;
    void sortPublicationsByYear();
    void sortPublications(PublicationSortKey key, bool ascending);
    void sortContracts(ContractSortKey key, bool ascending);
    std::vector<AuthorPtr> searchAuthors(const std::string& text) const;
    double calculateRoyalty(int contractId, double revenue) const;
};

class PublishingHousePrint : public PublishingHouseEditorial {
public:
    void addPrintShop(const std::string& name, const std::string& city, const std::string& address,
                      double pricePerPage, double setupFee);
    void updatePrintShop(int id, const std::string& name, const std::string& city,
                         const std::string& address, double pricePerPage, double setupFee) const;
    void removePrintShop(int id);
    int shopUsage(int shopId) const;

    PrintRequest& createPrintRequest(const PrintRequestCreation& data, int employeeId,
                                     const std::string& today);
    void updatePrintRequest(int id, const PrintRequestUpdate& data, int employeeId,
                            const std::string& today) const;
    void changePrintStatus(int id, PrintStatus next, int employeeId, const std::string& today,
                           const std::string& note = "") const;
    void updatePrintProgress(int id, long long printedPages, int employeeId, const std::string& today) const;
    std::string undoPrintAction(int id) const;
    std::string editPrintRequest(int id, const PrintRequestData& data, int employeeId,
                                 const std::string& today) const;
    void removePrintRequest(int id);
    void sortPrintRequests(PrintSortKey key, bool ascending);
    double printEstimate(int requestId) const;
    double printSpent(int requestId) const;
};

class PublishingHouseCatalog : public PublishingHousePrint {
public:
    StockInfo stockInfo(int publicationId) const;
    bool inCatalog(int publicationId) const;
    std::vector<int> catalogPublicationIds() const;
    CatalogItem catalogItem(int publicationId) const;
    void updateCatalogItem(int publicationId, double price, int minStock, const std::string& annotation);
    void setCatalogCover(int publicationId, std::string png);
    CatalogOrder& createOrder(int publicationId, const std::string& customer, int quantity, int employeeId,
                              const std::string& today);
    void changeOrderStatus(int orderId, OrderStatus next) const;
    void removeOrder(int orderId);
    std::vector<CatalogOrderPtr> ordersOf(int publicationId) const;
};

class PublishingHouseReports : public PublishingHouseCatalog {
protected:
    void appendContractNotifications(const std::string& today, int days,
                                     std::string& expiring, std::string& stale,
                                     std::string& unsignedContracts) const;
    void appendOverduePrintNotifications(const std::string& today, std::string& overdue) const;
    void appendLowStockNotifications(std::string& lowStock) const;

public:
    std::string buildContractReport(int contractId, const std::string& today,
                                    const std::string& preparedBy) const;
    std::string buildContractHtml(int contractId, const std::string& today,
                                  const std::string& preparedBy) const;
    std::string buildPrintOrderHtml(int requestId, const std::string& today,
                                    const std::string& preparedBy) const;
    std::string buildStatisticsHtml(const std::string& today) const;
    std::string buildNotifications(const std::string& today, int days = 60) const;
};

class PublishingHousePersistence : public PublishingHouseReports {
public:
    void loadSampleData();
};

class PublishingHouse : public PublishingHousePersistence {
public:
    void saveAll(const FileStorage& storage) const;
    void loadAll(const FileStorage& storage);
};
