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

                                                                       
class PublishingHouse {
    Repository<Author> authors_;
    Repository<Publication> publications_;
    Repository<Contract> contracts_;
    Repository<Genre> genres_;                              
    Repository<Employee> employees_;                                                  
    Repository<PrintShop> printShops_;                    
    Repository<PrintRequest> printRequests_;                    
    Repository<CatalogItem> catalogItems_;                                                  
    Repository<CatalogOrder> catalogOrders_;                      

    std::string employeeName(int employeeId) const;                         
    void validatePublication(const PublicationPtr& publication) const;
    void appendContractNotifications(const std::string& today, int days,
                                     std::string& expiring, std::string& stale,
                                     std::string& unsignedContracts) const;
    void appendOverduePrintNotifications(const std::string& today, std::string& overdue) const;
    void appendLowStockNotifications(std::string& lowStock) const;                                   

                                                                        
    std::pair<AuthorPtr, PublicationPtr> checkTerms(int authorId, int publicationId,
                                                    double royaltyPercent,
                                                    const std::string& signDate,
                                                    const std::string& expiryDate) const;

    friend class FileStorage;                                                   
public:
                     
    void addAuthor(Author author);                                                   
    void updateAuthor(int id, const Author& data);                              
    void removeAuthor(int id);                                                              
    std::pair<int, int> authorDependencies(int authorId) const;                          

                                
    void addGenre(const std::string& name);
    void renameGenre(int id, const std::string& newName);                              
    void removeGenre(int id);                                                                
    int genreUsage(const std::string& genre) const;                                     
    bool genreExists(const std::string& name) const;

                         
    EmployeePtr authenticate(const std::string& login, const std::string& password) const;
                                                                      
    EmployeePtr registerEmployee(const std::string& lastName, const std::string& firstName,
                                 const std::string& middleName, const std::string& position,
                                 const std::string& login, const std::string& password);
    static const std::vector<std::string>& positions();
    void assignEmployeePosition(int employeeId, const std::string& position);                          
    int employeeIdByLogin(const std::string& login) const;                 
    std::vector<ContractPtr> contractsOfEmployee(int employeeId) const;

                      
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
    void changeContractStatus(int contractId, ContractStatus status);
                                                                     
    void setContractSignatures(int contractId, std::string authorPng, std::string employeePng);
                                         
    std::string buildContractReport(int contractId, const std::string& today,
                                    const std::string& preparedBy) const;

    std::vector<PublicationPtr> searchByTitle(const std::string& text) const;
    std::vector<PublicationPtr> filterByGenre(const std::string& genre) const;
    void sortPublicationsByYear();
    void sortPublications(PublicationSortKey key, bool ascending);
    void sortContracts(ContractSortKey key, bool ascending);
    std::vector<AuthorPtr> searchAuthors(const std::string& text) const;                  

                                                   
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

                         
    void addPrintShop(const std::string& name, const std::string& city, const std::string& address,
                      double pricePerPage, double setupFee);
    void updatePrintShop(int id, const std::string& name, const std::string& city,
                         const std::string& address, double pricePerPage, double setupFee);
    void removePrintShop(int id);                                     
    int shopUsage(int shopId) const;

                               
    PrintRequest& createPrintRequest(int publicationId, int shopId, long long copies, BindingType binding,
                                     PrintPriority priority, double extraCosts, const std::string& note,
                                     int employeeId, const std::string& today);
                                                                                                              
    void updatePrintRequest(int id, int shopId, long long copies, BindingType binding, PrintPriority priority,
                            double extraCosts, const std::string& note, int employeeId, const std::string& today);
    void changePrintStatus(int id, PrintStatus next, int employeeId, const std::string& today,
                           const std::string& note = "");
    void updatePrintProgress(int id, long long printedPages, int employeeId, const std::string& today);
                                                                                                             
    std::string undoPrintAction(int id);
                                                                                                     
    std::string editPrintRequest(int id, const PrintRequestData& data, int employeeId, const std::string& today);

                                           
    StockInfo stockInfo(int publicationId) const;
    bool inCatalog(int publicationId) const;                                                        
    std::vector<int> catalogPublicationIds() const;                          
    CatalogItem catalogItem(int publicationId) const;                                                           
    void updateCatalogItem(int publicationId, double price, int minStock, const std::string& annotation);
    void setCatalogCover(int publicationId, std::string png);                                        
    CatalogOrder& createOrder(int publicationId, const std::string& customer, int quantity, int employeeId,
                              const std::string& today);
    void changeOrderStatus(int orderId, OrderStatus next);
    void removeOrder(int orderId);
    std::vector<CatalogOrderPtr> ordersOf(int publicationId) const;
    void removePrintRequest(int id);
    void sortPrintRequests(PrintSortKey key, bool ascending);
    double printEstimate(int requestId) const;
    double printSpent(int requestId) const;

                                           
    std::string buildContractHtml(int contractId, const std::string& today,
                                  const std::string& preparedBy) const;
    std::string buildPrintOrderHtml(int requestId, const std::string& today,
                                    const std::string& preparedBy) const;
    std::string buildStatisticsHtml(const std::string& today) const;
                                                                                                              
    std::string buildNotifications(const std::string& today, int days = 60) const;

    void loadSampleData();                                                    
    void ensureReferenceData();                                                             

    void saveAll(const FileStorage& storage) const;
    void loadAll(const FileStorage& storage);
};
