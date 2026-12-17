#pragma once
#include <string>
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

// Остатки издания: считаются по заявкам на печать и заказам из каталога
struct StockInfo {
    long long printed = 0;     // напечатано (заявки «Готова к выдаче» и «Выдана»)
    long long inTransit = 0;   // готово в типографии, но ещё не принято на склад
    long long received = 0;    // принято на склад (заявки «Выдана»)
    long long reserved = 0;    // под заказы «Новый» и «Оплачен»
    long long shipped = 0;     // выдано покупателям
    long long available() const { return received - reserved - shipped; }
};

// По какому полю сортировать издания / договоры
enum class PublicationSortKey { Id, Title, Author, Genre, Year, Type, Cost, Days };
enum class PrintSortKey { Id, Publication, Status, Planned, Progress, Estimate, Spent };
enum class ContractSortKey { Id, AuthorName, PublicationTitle, Royalty, SignDate, ExpiryDate, Status };

// Главный класс предметной области: хранит авторов, издания и договоры
class PublishingHouse {
    Repository<Author> authors_;
    Repository<Publication> publications_;
    Repository<Contract> contracts_;
    Repository<Genre> genres_;          // справочник жанров
    Repository<Employee> employees_;    // сотрудники, которые могут войти в программу
    Repository<PrintShop> printShops_;       // типографии
    Repository<PrintRequest> printRequests_; // заявки на печать
    Repository<CatalogItem> catalogItems_;   // карточки каталога (цена, обложка, аннотация)
    Repository<CatalogOrder> catalogOrders_; // заказы из каталога

    std::string employeeName(int employeeId) const;   // ФИО или «не указан»
    void validatePublication(const PublicationPtr& publication) const;   // общая проверка данных издания

    // Общая проверка условий договора для signContract и updateContract
    std::pair<AuthorPtr, PublicationPtr> checkTerms(int authorId, int publicationId,
                                                    double royaltyPercent,
                                                    const std::string& signDate,
                                                    const std::string& expiryDate) const;

    friend class FileStorage;   // загрузка восстанавливает репозитории напрямую
public:
    // --- авторы ---
    void addAuthor(Author author);                    // id назначается автоматически
    void updateAuthor(int id, const Author& data);    // изменить ФИО и контакты
    void removeAuthor(int id);                        // вместе с его изданиями и договорами
    std::pair<int, int> authorDependencies(int authorId) const;   // {изданий, договоров}

    // --- справочник жанров ---
    void addGenre(const std::string& name);
    void renameGenre(int id, const std::string& newName);   // обновляет жанр у изданий
    void removeGenre(int id);                               // нельзя, если жанр используется
    int genreUsage(const std::string& genre) const;         // число изданий этого жанра
    bool genreExists(const std::string& name) const;

    // --- сотрудники ---
    EmployeePtr authenticate(const std::string& login, const std::string& password) const;
    // Регистрация нового сотрудника: возвращает созданного сотрудника
    EmployeePtr registerEmployee(const std::string& lastName, const std::string& firstName,
                                 const std::string& middleName, const std::string& position,
                                 const std::string& login, const std::string& password);
    static const std::vector<std::string>& positions();
    void assignEmployeePosition(int employeeId, const std::string& position);   // допустимые должности
    int employeeIdByLogin(const std::string& login) const;   // 0, если нет
    std::vector<ContractPtr> contractsOfEmployee(int employeeId) const;

    // --- издания ---
    void addPublication(PublicationPtr publication);  // id назначается автоматически
    // Изменить издание полностью: data — новые значения (id игнорируется), тип тоже можно сменить.
    // Возвращает описание последствий (переоформленные договоры, пересчитанные заявки).
    std::string updatePublication(int id, const PublicationPtr& data);
    void removePublication(int id);                   // вместе с договорами на него
    PublicationPtr findPublication(int id) const;

    // --- договоры ---
    Contract& signContract(int authorId, int publicationId, double royaltyPercent,
                           std::string signDate, std::string expiryDate, int employeeId = 0);
    Contract& updateContract(int contractId, int authorId, int publicationId,
                             double royaltyPercent, std::string signDate,
                             std::string expiryDate);   // изменить условия полностью
    void removeContract(int contractId);
    void changeContractStatus(int contractId, ContractStatus status);
    // Подписи от руки: PNG-изображения (пустая строка — подписи нет)
    void setContractSignatures(int contractId, std::string authorPng, std::string employeePng);
    // Текстовый отчёт по одному договору
    std::string buildContractReport(int contractId, const std::string& today,
                                    const std::string& preparedBy) const;

    std::vector<PublicationPtr> searchByTitle(const std::string& text) const;
    std::vector<PublicationPtr> filterByGenre(const std::string& genre) const;
    void sortPublicationsByYear();
    void sortPublications(PublicationSortKey key, bool ascending);
    void sortContracts(ContractSortKey key, bool ascending);
    std::vector<AuthorPtr> searchAuthors(const std::string& text) const;   // поиск по ФИО

    // Гонорар автора по договору с выручки revenue
    double calculateRoyalty(int contractId, double revenue) const;

    const Repository<Author>& authors() const { return authors_; }
    const Repository<Publication>& publications() const { return publications_; }
    const Repository<Contract>& contracts() const { return contracts_; }
    const Repository<Genre>& genres() const { return genres_; }
    const Repository<Employee>& employees() const { return employees_; }
    const Repository<PrintShop>& printShops() const { return printShops_; }
    const Repository<PrintRequest>& printRequests() const { return printRequests_; }
    const Repository<CatalogItem>& catalogItems() const { return catalogItems_; }
    const Repository<CatalogOrder>& catalogOrders() const { return catalogOrders_; }

    // --- типографии ---
    void addPrintShop(const std::string& name, const std::string& city, const std::string& address,
                      double pricePerPage, double setupFee);
    void updatePrintShop(int id, const std::string& name, const std::string& city,
                         const std::string& address, double pricePerPage, double setupFee);
    void removePrintShop(int id);   // нельзя, если по ней есть заявки
    int shopUsage(int shopId) const;

    // --- заявки на печать ---
    PrintRequest& createPrintRequest(int publicationId, int shopId, long long copies, BindingType binding,
                                     PrintPriority priority, double extraCosts, const std::string& note,
                                     int employeeId, const std::string& today);
    // Тираж, типография, переплёт и срочность меняются до начала печати; расходы и примечание — до завершения
    void updatePrintRequest(int id, int shopId, long long copies, BindingType binding, PrintPriority priority,
                            double extraCosts, const std::string& note, int employeeId, const std::string& today);
    void changePrintStatus(int id, PrintStatus next, int employeeId, const std::string& today,
                           const std::string& note = "");
    void updatePrintProgress(int id, long long printedPages, int employeeId, const std::string& today);
    // Отмена последнего действия по заявке (статус, ход печати или расходы); возвращает описание отменённого
    std::string undoPrintAction(int id);
    // Изменение всех полей заявки вручную; возвращает описание изменений («» — ничего не изменилось)
    std::string editPrintRequest(int id, const PrintRequestData& data, int employeeId, const std::string& today);

    // --- каталог напечатанных изданий ---
    StockInfo stockInfo(int publicationId) const;
    bool inCatalog(int publicationId) const;                   // есть напечатанный тираж или заказы
    std::vector<int> catalogPublicationIds() const;            // по названию
    CatalogItem catalogItem(int publicationId) const;          // сохранённая карточка или значения по умолчанию
    void updateCatalogItem(int publicationId, double price, int minStock, const std::string& annotation);
    void setCatalogCover(int publicationId, std::string png);  // PNG; пустая строка — убрать обложку
    CatalogOrder& createOrder(int publicationId, const std::string& customer, int quantity, int employeeId,
                              const std::string& today);
    void changeOrderStatus(int orderId, OrderStatus next);
    void removeOrder(int orderId);
    std::vector<CatalogOrderPtr> ordersOf(int publicationId) const;
    void removePrintRequest(int id);
    void sortPrintRequests(PrintSortKey key, bool ascending);
    double printEstimate(int requestId) const;
    double printSpent(int requestId) const;

    // --- отчёты (HTML для PDF и окон) ---
    std::string buildContractHtml(int contractId, const std::string& today,
                                  const std::string& preparedBy) const;
    std::string buildPrintOrderHtml(int requestId, const std::string& today,
                                    const std::string& preparedBy) const;
    std::string buildStatisticsHtml(const std::string& today) const;
    // Что требует внимания: договоры, срок которых скоро истекает, просроченные заявки, договоры без подписей
    std::string buildNotifications(const std::string& today, int days = 60) const;

    void loadSampleData();        // заменить текущие данные демонстрационными
    void ensureReferenceData();   // сотрудники и жанры по умолчанию, если справочники пусты

    void saveAll(const FileStorage& storage) const;
    void loadAll(const FileStorage& storage);
};
