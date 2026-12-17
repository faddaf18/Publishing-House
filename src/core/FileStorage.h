#pragma once
#include <iosfwd>
#include <string>
#include "Publication.h"
#include "Repository.h"

class PublishingHouse;

// Текстовое хранилище: по одному файлу на каждый вид объектов,
// подписи договоров — отдельные PNG-файлы в папке signatures.
// Все пути передаются в UTF-8, поэтому кириллица в пути (например, имя пользователя Windows) допустима.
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
public:
    explicit FileStorage(std::string dataDir);

    const std::string& dataDir() const { return dataDir_; }
    bool hasData() const;   // есть ли уже сохранённые данные

    // Сотрудники сохраняются отдельно: новая регистрация не должна ждать общего сохранения
    void saveEmployees(const PublishingHouse& house) const;
    void loadEmployees(PublishingHouse& house) const;   // если файла нет — ничего не меняется

    void saveAll(const PublishingHouse& house) const;
    void loadAll(PublishingHouse& house) const;
};
