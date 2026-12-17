#include "FileStorage.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <type_traits>
#include "Author.h"
#include "CatalogItem.h"
#include "CatalogOrder.h"
#include "Contract.h"
#include "EBook.h"
#include "Employee.h"
#include "Exceptions.h"
#include "Genre.h"
#include "PrintBook.h"
#include "PrintRequest.h"
#include "PrintShop.h"
#include "PublishingHouse.h"

namespace fs = std::filesystem;

namespace {
// Строка UTF-8 -> путь. Без этого на Windows кириллица в пути читается как ANSI и файл не открывается.
fs::path toPath(const std::string& utf8) {
    return fs::path(std::u8string(utf8.begin(), utf8.end()));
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
    return signaturesDir_ + "/contract_" + std::to_string(contractId) + "_" + who + ".png";
}

std::string FileStorage::coverFile(int publicationId) const {
    return coversDir_ + "/publication_" + std::to_string(publicationId) + ".png";
}

// Запись: по одному объекту в строке, через operator<<
template <typename T>
void FileStorage::save(const Repository<T>& repo, const std::string& fileName) const {
    std::ofstream out(toPath(fileName), std::ios::trunc);
    if (!out) throw PublishingException("Не удалось открыть файл для записи: " + fileName);
    for (const auto& item : repo) out << *item << '\n';
    if (!out) throw PublishingException("Ошибка записи в файл: " + fileName);
}

// Чтение: строка за строкой. Отсутствующий файл = пустой репозиторий.
// Для Publication нужна фабрика (readPublication), для остальных — operator>>.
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

// Определяем тип по первому слову строки, создаём объект и читаем его целиком
PublicationPtr FileStorage::readPublication(std::istream& is) const {
    auto start = is.tellg();
    std::string tag;
    is >> tag;
    is.clear();
    is.seekg(start);

    PublicationPtr p;
    if (tag == "PrintBook")
        p = std::make_shared<PrintBook>(0, "", "", 0, 0, 0, CoverType::Soft, 0);
    else if (tag == "EBook")
        p = std::make_shared<EBook>(0, "", "", 0, 0, 0.0, EBookFormat::PDF);
    else
        return nullptr;
    is >> *p;
    return p;
}

void FileStorage::savePrintHistory(const PublishingHouse& house) const {
    std::ofstream out(toPath(printHistoryFile_), std::ios::trunc);
    if (!out) throw PublishingException("Не удалось открыть файл для записи: " + printHistoryFile_);

    for (const auto& request : house.printRequests_) {
        for (const auto& event : request->getHistory()) {
            out << request->getId() << ' ' << std::quoted(event.date) << ' '
                << static_cast<int>(event.status) << ' ' << event.employeeId << ' '
                << std::quoted(event.note) << ' ' << static_cast<int>(event.prevStatus) << ' '
                << event.prevPrinted << ' ' << event.prevExtra << '\n';
        }
    }
    if (!out) throw PublishingException("Ошибка записи в файл: " + printHistoryFile_);
}

void FileStorage::saveSignatures(const PublishingHouse& house) const {
    std::error_code error;
    fs::remove_all(toPath(signaturesDir_), error);
    bool directoryCreated = false;

    for (const auto& contract : house.contracts_) {
        const std::pair<const char*, const std::string*> signatures[] = {
            {"author", &contract->getAuthorSignature()},
            {"employee", &contract->getEmployeeSignature()}
        };
        for (const auto& [owner, data] : signatures) {
            if (data->empty()) continue;
            if (!directoryCreated) {
                fs::create_directories(toPath(signaturesDir_), error);
                if (error) throw PublishingException("Не удалось создать папку: " + signaturesDir_);
                directoryCreated = true;
            }
            const std::string fileName = signatureFile(contract->getId(), owner);
            std::ofstream out(toPath(fileName), std::ios::binary | std::ios::trunc);
            if (!out) throw PublishingException("Не удалось записать подпись: " + fileName);
            out.write(data->data(), static_cast<std::streamsize>(data->size()));
            if (!out) throw PublishingException("Ошибка записи подписи: " + fileName);
        }
    }
}

void FileStorage::saveCovers(const PublishingHouse& house) const {
    std::error_code error;
    fs::remove_all(toPath(coversDir_), error);
    bool directoryCreated = false;

    for (const auto& item : house.catalogItems_) {
        if (!item->hasCover()) continue;
        if (!directoryCreated) {
            fs::create_directories(toPath(coversDir_), error);
            if (error) throw PublishingException("Не удалось создать папку: " + coversDir_);
            directoryCreated = true;
        }
        const std::string fileName = coverFile(item->getPublicationId());
        std::ofstream out(toPath(fileName), std::ios::binary | std::ios::trunc);
        if (!out) throw PublishingException("Не удалось записать обложку: " + fileName);
        const std::string& cover = item->getCover();
        out.write(cover.data(), static_cast<std::streamsize>(cover.size()));
        if (!out) throw PublishingException("Ошибка записи обложки: " + fileName);
    }
}

void FileStorage::saveAll(const PublishingHouse& house) const {
    std::error_code error;
    fs::create_directories(toPath(dataDir_), error);
    if (error) throw PublishingException("Не удалось создать папку: " + dataDir_);

    save(house.authors_, authorsFile_);
    save(house.employees_, employeesFile_);
    save(house.genres_, genresFile_);
    save(house.publications_, publicationsFile_);
    save(house.contracts_, contractsFile_);
    save(house.printShops_, printShopsFile_);
    save(house.printRequests_, printRequestsFile_);
    save(house.catalogItems_, catalogFile_);
    save(house.catalogOrders_, ordersFile_);

    savePrintHistory(house);
    saveSignatures(house);
    saveCovers(house);
}

void FileStorage::loadAll(PublishingHouse& house) const {
    // Сначала читаем во временные репозитории: при ошибке данные в программе не портятся
    Repository<Author> authors;
    Repository<Employee> employees;
    Repository<Genre> genres;
    Repository<Publication> publications;
    Repository<Contract> contracts;

    load(authors, authorsFile_);
    load(employees, employeesFile_);
    load(genres, genresFile_);
    load(publications, publicationsFile_);
    for (const auto& p : publications) {
        try { authors.findById(p->getAuthorId()); }
        catch (const PublishingException&) { throw FileCorruptedException(publicationsFile_); }
    }

    Repository<PrintShop> shops;
    Repository<PrintRequest> requests;
    load(shops, printShopsFile_);
    load(requests, printRequestsFile_);
    for (const auto& r : requests) {
        try {
            publications.findById(r->getPublicationId());
            shops.findById(r->getShopId());
            if (r->getEmployeeId() != 0) employees.findById(r->getEmployeeId());
        } catch (const PublishingException&) {
            throw FileCorruptedException(printRequestsFile_);
        }
    }
    {   // история заявок
        std::ifstream hist(toPath(printHistoryFile_));
        std::string hline;
        while (hist && std::getline(hist, hline)) {
            if (hline.empty()) continue;
            std::istringstream hs(hline);
            int requestId, status, employeeId;
            std::string date, note;
            if (!(hs >> requestId >> std::quoted(date) >> status >> employeeId >> std::quoted(note)) ||
                status < 0 || status > 6)
                throw FileCorruptedException(printHistoryFile_);
            // снимок состояния «до действия» нужен для отмены; в файлах старой версии его нет
            int prevStatus = 0;
            long long prevPrinted = -1;
            double prevExtra = 0;
            if (!(hs >> prevStatus >> prevPrinted >> prevExtra) || prevStatus < 0 || prevStatus > 6) {
                prevStatus = 0;
                prevPrinted = -1;
                prevExtra = 0;
            }
            try {
                requests.findById(requestId)->addEvent({date, static_cast<PrintStatus>(status), employeeId, note,
                                                        static_cast<PrintStatus>(prevStatus), prevPrinted, prevExtra});
            } catch (const PublishingException&) {
                throw FileCorruptedException(printHistoryFile_);
            }
        }
    }

    // Договоры: id автора и издания заменяем указателями; сотрудник и подписи — необязательные
    std::ifstream in(toPath(contractsFile_));
    std::string line;
    while (in && std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        int id, authorId, publicationId, status;
        double royalty;
        std::string signDate, expiryDate;
        if (!(iss >> id >> authorId >> publicationId >> royalty
                  >> std::quoted(signDate) >> std::quoted(expiryDate) >> status) ||
            status < 0 || status > 4)
            throw FileCorruptedException(contractsFile_);
        int employeeId = 0;
        if (!(iss >> employeeId)) employeeId = 0;   // файлы старой версии без этого поля
        try {
            auto author = authors.findById(authorId);
            auto publication = publications.findById(publicationId);
            if (employeeId != 0) employees.findById(employeeId);
            auto c = std::make_shared<Contract>(id, author.get(), publication.get(),
                                                royalty, signDate, expiryDate);
            c->setStatus(static_cast<ContractStatus>(status));
            c->setEmployeeId(employeeId);
            contracts.add(c);
        } catch (const PublishingException&) {
            throw FileCorruptedException(contractsFile_);
        }
    }

    // Подписи: файл есть — подпись есть
    auto readBinary = [](const std::string& file) {
        std::ifstream f(toPath(file), std::ios::binary);
        if (!f) return std::string();
        return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    };
    for (const auto& c : contracts)
        c->setSignatures(readBinary(signatureFile(c->getId(), "author")),
                         readBinary(signatureFile(c->getId(), "employee")));

    // каталог: карточки, обложки и заказы
    Repository<CatalogItem> catalogItems;
    Repository<CatalogOrder> catalogOrders;
    load(catalogItems, catalogFile_);
    load(catalogOrders, ordersFile_);
    for (const auto& item : catalogItems) {
        try { publications.findById(item->getPublicationId()); }
        catch (const PublishingException&) { throw FileCorruptedException(catalogFile_); }
        item->setCover(readBinary(coverFile(item->getPublicationId())));
    }
    for (const auto& order : catalogOrders) {
        try {
            publications.findById(order->getPublicationId());
            if (order->getEmployeeId() != 0) employees.findById(order->getEmployeeId());
        } catch (const PublishingException&) {
            throw FileCorruptedException(ordersFile_);
        }
    }

    house.authors_ = std::move(authors);
    house.employees_ = std::move(employees);
    house.genres_ = std::move(genres);
    house.publications_ = std::move(publications);
    house.contracts_ = std::move(contracts);
    house.printShops_ = std::move(shops);
    house.printRequests_ = std::move(requests);
    house.catalogItems_ = std::move(catalogItems);
    house.catalogOrders_ = std::move(catalogOrders);
    house.ensureReferenceData();   // сотрудники и жанры по умолчанию для данных старой версии
}

void FileStorage::saveEmployees(const PublishingHouse& house) const {
    std::error_code ec;
    fs::create_directories(toPath(dataDir_), ec);
    if (ec) throw PublishingException("Не удалось создать папку: " + dataDir_);
    save(house.employees_, employeesFile_);
}

void FileStorage::loadEmployees(PublishingHouse& house) const {
    Repository<Employee> employees;
    load(employees, employeesFile_);
    if (employees.size() == 0) return;   // файла нет или он пуст
    house.employees_ = std::move(employees);
    house.ensureReferenceData();
}
