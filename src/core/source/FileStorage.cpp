#include <utility>
#include "core/headers/FileStorage.h"
#include <array>
#include <filesystem>
#include <format>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <type_traits>
#include "core/headers/Author.h"
#include "core/headers/CatalogItem.h"
#include "core/headers/CatalogOrder.h"
#include "core/headers/Contract.h"
#include "core/headers/EBook.h"
#include "core/headers/Employee.h"
#include "core/headers/Genre.h"
#include "core/headers/PrintBook.h"
#include "core/headers/PrintRequest.h"
#include "core/headers/PrintShop.h"
#include "core/headers/PublishingHouse.h"
#include "core/headers/Logger.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/FileCorruptedException.h"

namespace fs = std::filesystem;

namespace {
                                                                                                       
fs::path toPath(std::string_view utf8) {
    return fs::path(std::u8string(utf8.begin(), utf8.end()));
}

std::string readBinaryFile(std::string_view fileName) {
    std::ifstream input(toPath(fileName), std::ios::binary);
    if (!input) return {};
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void ensureDirectory(std::string_view directory, std::error_code& error) {
    fs::create_directories(toPath(directory), error);
    if (error) throw PublishingException(std::format("Не удалось создать папку: {}", directory));
}
}

FileStorage::FileStorage(std::string dataDir)
    : dataDir_(std::move(dataDir)),
      authorsFile_(dataDir_ + "/authors.txt"),
      employeesFile_(dataDir_ + "/employees.txt"),
      genresFile_(dataDir_ + "/genres.txt"),
      publicationsFile_(dataDir_ + "/publications.txt"),
      contractsFile_(dataDir_ + "/contracts.txt"),
      printShopsFile_(dataDir_ + "/print_shops.txt"),
      printRequestsFile_(dataDir_ + "/print_requests.txt"),
      printHistoryFile_(dataDir_ + "/print_history.txt"),
      signaturesDir_(dataDir_ + "/signatures"),
      catalogFile_(dataDir_ + "/catalog.txt"),
      ordersFile_(dataDir_ + "/catalog_orders.txt"),
      coversDir_(dataDir_ + "/covers") {}

bool FileStorage::hasData() const {
    std::error_code ec;
    return fs::exists(toPath(authorsFile_), ec) || fs::exists(toPath(contractsFile_), ec);
}

std::string FileStorage::signatureFile(int contractId, const char* who) const {
    return std::format("{}/contract_{}_{}.png", signaturesDir_, contractId, who);
}

std::string FileStorage::coverFile(int publicationId) const {
    return std::format("{}/publication_{}.png", coversDir_, publicationId);
}

                                                       
template <typename T>
void FileStorage::save(const Repository<T>& repo, const std::string& fileName) const {
    std::ofstream out(toPath(fileName), std::ios::trunc);
    if (!out) throw PublishingException(std::format("Не удалось открыть файл для записи: {}", fileName));
    for (const auto& item : repo) out << *item << '\n';
    if (!out) throw PublishingException(std::format("Ошибка записи в файл: {}", fileName));
}

                                                                      
                                                                               
template <typename T>
void FileStorage::load(Repository<T>& repo, const std::string& fileName) const {
    std::ifstream in(toPath(fileName));
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::shared_ptr<T> item;
        if constexpr (std::is_same_v<T, Publication>) {
            item = readPublication(iss);
        } else {
            item = std::make_shared<T>();
            iss >> *item;
        }
        if (!item || iss.fail()) throw FileCorruptedException(fileName);
        try {
            repo.add(item);
        } catch (const PublishingException&) {
            throw FileCorruptedException(fileName);
        }
    }
}

                                                                              
PublicationPtr FileStorage::readPublication(std::istream& is) const {
    auto start = is.tellg();
    std::string tag;
    is >> tag;
    is.clear();
    is.seekg(start);

    PublicationPtr p;
    if (tag == "PrintBook")
        p = std::make_shared<PrintBook>(PrintBookData{0, "", "", 0, 0, 0, CoverType::Soft, 0});
    else if (tag == "EBook")
        p = std::make_shared<EBook>(0, "", "", 0, 0, 0.0, EBookFormat::PDF);
    else
        return nullptr;
    is >> *p;
    return p;
}

void FileStorage::savePrintHistory(const PublishingHouse& house) const {
    std::ofstream out(toPath(printHistoryFile_), std::ios::trunc);
    if (!out) throw PublishingException(std::format("Не удалось открыть файл для записи: {}", printHistoryFile_));

    for (const auto& request : house.data_.printRequests) {
        for (const auto& event : request->getHistory()) {
            out << request->getId() << ' ' << std::quoted(event.date) << ' '
                << util::toUnderlying(event.status) << ' ' << event.employeeId << ' '
                << std::quoted(event.note) << ' ' << util::toUnderlying(event.prevStatus) << ' '
                << event.prevPrinted << ' ' << event.prevExtra << '\n';
        }
    }
    if (!out) throw PublishingException(std::format("Ошибка записи в файл: {}", printHistoryFile_));
}

void FileStorage::saveSignatures(const PublishingHouse& house) const {
    std::error_code error;
    fs::remove_all(toPath(signaturesDir_), error);
    bool directoryCreated = false;

    for (const auto& contract : house.data_.contracts) {
        const std::array<std::pair<const char*, const std::string*>, 2> signatures{{
            {"author", &contract->getAuthorSignature()},
            {"employee", &contract->getEmployeeSignature()}
        }};
        for (const auto& [owner, data] : signatures) {
            if (data->empty()) continue;
            if (!directoryCreated) {
                ensureDirectory(signaturesDir_, error);
                directoryCreated = true;
            }
            const std::string fileName = signatureFile(contract->getId(), owner);
            std::ofstream out(toPath(fileName), std::ios::binary | std::ios::trunc);
            if (!out) throw PublishingException(std::format("Не удалось записать подпись: {}", fileName));
            out.write(data->data(), static_cast<std::streamsize>(data->size()));
            if (!out) throw PublishingException(std::format("Ошибка записи подписи: {}", fileName));
        }
    }
}

void FileStorage::saveCovers(const PublishingHouse& house) const {
    std::error_code error;
    fs::remove_all(toPath(coversDir_), error);
    bool directoryCreated = false;

    for (const auto& item : house.data_.catalogItems) {
        if (!item->hasCover()) continue;
        if (!directoryCreated) {
            ensureDirectory(coversDir_, error);
            directoryCreated = true;
        }
        const std::string fileName = coverFile(item->getPublicationId());
        std::ofstream out(toPath(fileName), std::ios::binary | std::ios::trunc);
        if (!out) throw PublishingException(std::format("Не удалось записать обложку: {}", fileName));
        const std::string& cover = item->getCover();
        out.write(cover.data(), static_cast<std::streamsize>(cover.size()));
        if (!out) throw PublishingException(std::format("Ошибка записи обложки: {}", fileName));
    }
}

void FileStorage::saveAll(const PublishingHouse& house) const {
    std::error_code error;
    fs::create_directories(toPath(dataDir_), error);
    if (error) throw PublishingException(std::format("Не удалось создать папку: {}", dataDir_));

    save(house.data_.authors, authorsFile_);
    save(house.data_.employees, employeesFile_);
    save(house.data_.genres, genresFile_);
    save(house.data_.publications, publicationsFile_);
    save(house.data_.contracts, contractsFile_);
    save(house.data_.printShops, printShopsFile_);
    save(house.data_.printRequests, printRequestsFile_);
    save(house.data_.catalogItems, catalogFile_);
    save(house.data_.catalogOrders, ordersFile_);

    savePrintHistory(house);
    saveSignatures(house);
    saveCovers(house);
    Logger::info("STORAGE", std::format("Сохранение данных завершено; каталог={}", dataDir_));
}

void FileStorage::loadPrintHistory(const Repository<PrintRequest>& requests) const {
    std::ifstream history(toPath(printHistoryFile_));
    std::string line;
    while (std::getline(history, line)) {
        if (line.empty()) continue;
        std::istringstream input(line);
        int requestId = 0;
        int status = 0;
        int employeeId = 0;
        std::string date;
        std::string note;
        if (!(input >> requestId >> std::quoted(date) >> status >> employeeId >> std::quoted(note)) ||
            status < 0 || status > 6) {
            throw FileCorruptedException(printHistoryFile_);
        }

        int previousStatus = 0;
        long long previousPrinted = -1;
        double previousExtra = 0.0;
        if (!(input >> previousStatus >> previousPrinted >> previousExtra) ||
            previousStatus < 0 || previousStatus > 6) {
            previousStatus = 0;
            previousPrinted = -1;
            previousExtra = 0.0;
        }

        try {
            requests.findById(requestId)->addEvent({date, static_cast<PrintStatus>(status), employeeId, note,
                static_cast<PrintStatus>(previousStatus), previousPrinted, previousExtra});
        } catch (const PublishingException&) {
            throw FileCorruptedException(printHistoryFile_);
        }
    }
}

void FileStorage::loadContracts(const Repository<Author>& authors,
                                const Repository<Publication>& publications,
                                const Repository<Employee>& employees,
                                Repository<Contract>& contracts) const {
    std::ifstream input(toPath(contractsFile_));
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) continue;
        std::istringstream record(line);
        int id = 0;
        int authorId = 0;
        int publicationId = 0;
        int status = 0;
        double royalty = 0.0;
        std::string signDate;
        std::string expiryDate;
        if (!(record >> id >> authorId >> publicationId >> royalty >> std::quoted(signDate) >>
              std::quoted(expiryDate) >> status) || status < 0 || status > 4) {
            throw FileCorruptedException(contractsFile_);
        }
        int employeeId = 0;
        if (!(record >> employeeId)) employeeId = 0;                                          
        try {
            auto author = authors.findById(authorId);
            auto publication = publications.findById(publicationId);
            if (employeeId != 0) employees.findById(employeeId);
            auto contract = std::make_shared<Contract>(id, author.get(), publication.get(), royalty,
                                                       signDate, expiryDate);
            contract->setStatus(static_cast<ContractStatus>(status));
            contract->setEmployeeId(employeeId);
            contracts.add(contract);
        } catch (const PublishingException&) {
            throw FileCorruptedException(contractsFile_);
        }
    }

    for (const auto& contract : contracts) {
        contract->setSignatures(readBinaryFile(signatureFile(contract->getId(), "author")),
                                readBinaryFile(signatureFile(contract->getId(), "employee")));
    }
}

void FileStorage::loadCatalogData(const Repository<Publication>& publications,
                                  const Repository<Employee>& employees,
                                  Repository<CatalogItem>& catalogItems,
                                  Repository<CatalogOrder>& catalogOrders) const {
    load(catalogItems, catalogFile_);
    load(catalogOrders, ordersFile_);
    for (const auto& item : catalogItems) {
        try {
            publications.findById(item->getPublicationId());
        } catch (const PublishingException&) {
            throw FileCorruptedException(catalogFile_);
        }
        item->setCover(readBinaryFile(coverFile(item->getPublicationId())));
    }
    for (const auto& order : catalogOrders) {
        try {
            publications.findById(order->getPublicationId());
            if (order->getEmployeeId() != 0) employees.findById(order->getEmployeeId());
        } catch (const PublishingException&) {
            throw FileCorruptedException(ordersFile_);
        }
    }
}

void FileStorage::loadAll(PublishingHouse& house) const {
                                                                                          
    Repository<Author> authors;
    Repository<Employee> employees;
    Repository<Genre> genres;
    Repository<Publication> publications;
    Repository<Contract> contracts;
    Repository<PrintShop> shops;
    Repository<PrintRequest> requests;
    Repository<CatalogItem> catalogItems;
    Repository<CatalogOrder> catalogOrders;

    load(authors, authorsFile_);
    load(employees, employeesFile_);
    load(genres, genresFile_);
    load(publications, publicationsFile_);
    for (const auto& publication : publications) {
        try {
            authors.findById(publication->getAuthorId());
        } catch (const PublishingException&) {
            throw FileCorruptedException(publicationsFile_);
        }
    }

    load(shops, printShopsFile_);
    load(requests, printRequestsFile_);
    for (const auto& request : requests) {
        try {
            publications.findById(request->getPublicationId());
            shops.findById(request->getShopId());
            if (request->getEmployeeId() != 0) employees.findById(request->getEmployeeId());
        } catch (const PublishingException&) {
            throw FileCorruptedException(printRequestsFile_);
        }
    }

    loadPrintHistory(requests);
    loadContracts(authors, publications, employees, contracts);
    loadCatalogData(publications, employees, catalogItems, catalogOrders);

    house.data_.authors = std::move(authors);
    house.data_.employees = std::move(employees);
    house.data_.genres = std::move(genres);
    house.data_.publications = std::move(publications);
    house.data_.contracts = std::move(contracts);
    house.data_.printShops = std::move(shops);
    house.data_.printRequests = std::move(requests);
    house.data_.catalogItems = std::move(catalogItems);
    house.data_.catalogOrders = std::move(catalogOrders);
    house.ensureReferenceData();
    Logger::info("STORAGE", std::format("Загрузка данных завершена; каталог={}", dataDir_));
}

void FileStorage::saveEmployees(const PublishingHouse& house) const {
    std::error_code ec;
    fs::create_directories(toPath(dataDir_), ec);
    if (ec) throw PublishingException(std::format("Не удалось создать папку: {}", dataDir_));
    save(house.data_.employees, employeesFile_);
    Logger::info("STORAGE", std::format("Сохранены данные сотрудников; файл={}", employeesFile_));
}

void FileStorage::loadEmployees(PublishingHouse& house) const {
    Repository<Employee> employees;
    load(employees, employeesFile_);
    if (employees.size() == 0) return;                           
    house.data_.employees = std::move(employees);
    house.ensureReferenceData();
}
