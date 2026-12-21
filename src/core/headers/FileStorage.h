#pragma once
#include <iosfwd>
#include <string>
#include "core/headers/Publication.h"
#include "core/headers/Repository.h"

class PublishingHouse;
class PrintRequest;
class Author;
class Employee;
class Contract;
class CatalogItem;
class CatalogOrder;

                                                               
                                                              
                                                                                                        
class FileStorage {
    std::string dataDir_;
    std::string authorsFile_;
    std::string employeesFile_;
    std::string genresFile_;
    std::string publicationsFile_;
    std::string contractsFile_;
    std::string printShopsFile_;
    std::string printRequestsFile_;
    std::string printHistoryFile_;
    std::string signaturesDir_;
    std::string catalogFile_;
    std::string ordersFile_;
    std::string coversDir_;

    template <typename T>
    void save(const Repository<T>& repo, const std::string& fileName) const;
    template <typename T>
    void load(Repository<T>& repo, const std::string& fileName) const;

    PublicationPtr readPublication(std::istream& is) const;
    std::string signatureFile(int contractId, const char* who) const;
    std::string coverFile(int publicationId) const;
    void savePrintHistory(const PublishingHouse& house) const;
    void saveSignatures(const PublishingHouse& house) const;
    void saveCovers(const PublishingHouse& house) const;
    void loadPrintHistory(const Repository<PrintRequest>& requests) const;
    void loadContracts(const Repository<Author>& authors, const Repository<Publication>& publications,
                       const Repository<Employee>& employees, Repository<Contract>& contracts) const;
    void loadCatalogData(const Repository<Publication>& publications, const Repository<Employee>& employees,
                         Repository<CatalogItem>& catalogItems, Repository<CatalogOrder>& catalogOrders) const;
public:
    explicit FileStorage(std::string dataDir);

    const std::string& dataDir() const { return dataDir_; }
    bool hasData() const;                                    

                                                                                           
    void saveEmployees(const PublishingHouse& house) const;
    void loadEmployees(PublishingHouse& house) const;                                         

    void saveAll(const PublishingHouse& house) const;
    void loadAll(PublishingHouse& house) const;
};
