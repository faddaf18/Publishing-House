                                                                              
                                                                         
#include <algorithm>
#include <array>
#include <sstream>
#include <utility>
#include <format>
#include "core/headers/EBook.h"
#include "core/headers/PrintBook.h"
#include "core/headers/PublishingHouse.h"
#include "core/headers/Utils.h"
#include "core/headers/Logger.h"
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/InvalidInputException.h"

                                           

void PublishingHousePeople::updateAuthor(int id, const Author& data) const {
    auto author = repositories().authors.findById(id);
    Author updated = *author;                                                               
    updated.setName(data.getLastName(), data.getFirstName(), data.getMiddleName());
    updated.setContacts(data.getEmail(), data.getPhone());
    *author = updated;
    Logger::info("AUTHOR", std::format("Изменены данные автора id={}", id));
}

std::pair<int, int> PublishingHousePeople::authorDependencies(int authorId) const {
    repositories().authors.findById(authorId);
    int pubs = 0;
    int contracts = 0;
    for (const auto& p : repositories().publications) if (p->getAuthorId() == authorId) ++pubs;
    for (const auto& c : repositories().contracts) if (c->getAuthor()->getId() == authorId) ++contracts;
    return {pubs, contracts};
}

void PublishingHousePeople::removeAuthor(int id) {
    repositories().authors.findById(id);
    std::vector<int> pubIds;
    for (const auto& p : repositories().publications) if (p->getAuthorId() == id) pubIds.push_back(p->getId());
    for (int pid : pubIds) removePublicationRecords(pid);                                                   
    repositories().authors.removeById(id);
    Logger::info("AUTHOR", std::format("Удалён автор id={}", id));
}

                                                      

namespace {
const std::array<const char*, 9> kDefaultGenres{"Роман", "Проза", "Детектив", "Фантастика", "Поэзия",
                                                   "Детская литература", "Научно-популярная", "История",
                                                   "Учебник"};

void validateEmployeeNameFields(std::string_view lastName, std::string_view firstName,
                                std::string_view middleName) {
    if (!util::isValidName(std::string(lastName))) throw InvalidInputException("Фамилия");
    if (!util::isValidName(std::string(firstName))) throw InvalidInputException("Имя");
    if (!middleName.empty() && !util::isValidName(std::string(middleName))) {
        throw InvalidInputException("Отчество");
    }
}

void validateEmployeePosition(std::string_view position) {
    if (!util::containsValue(PublishingHousePeople::positions(), position)) {
        throw InvalidInputException("должность (значение не поддерживается)");
    }
}

void validateEmployeeLogin(std::string_view login, bool loginAlreadyUsed) {
    if (!util::isValidLogin(std::string(login)) || login.size() < 3) {
        throw InvalidInputException("логин (3–30 символов: буквы любого алфавита, цифры, точка, дефис, подчёркивание)");
    }
    if (loginAlreadyUsed) {
        throw PublishingException(std::format("Логин «{}» уже занят", login));
    }
}

void validateEmployeePassword(std::string_view login, std::string_view password) {
    const bool hasLetter = std::ranges::any_of(password, [](char value) {
        return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z');
    });
    if (const bool hasDigit = std::ranges::any_of(password, [](char value) { return value >= '0' && value <= '9'; });
        password.size() < 6 || password.size() > 50 || !hasLetter || !hasDigit) {
        throw InvalidInputException("пароль (не короче 6 символов, должны быть буквы и цифры)");
    }
    if (util::toLowerUtf8(password) == util::toLowerUtf8(login)) {
        throw InvalidInputException("пароль (не должен совпадать с логином)");
    }
}
}

bool PublishingHousePeople::genreExists(std::string_view name) const {
    const std::string low = util::toLowerUtf8(name);
    return std::ranges::any_of(repositories().genres, [&low](const GenrePtr& g) {
        return util::toLowerUtf8(g->getName()) == low;
    });
}

int PublishingHousePeople::genreUsage(std::string_view genre) const {
    int n = 0;
    for (const auto& p : repositories().publications) if (p->getGenre() == genre) ++n;
    return n;
}

void PublishingHousePeople::addGenre(const std::string& name) {
    if (!util::isValidName(name)) throw InvalidInputException("название жанра (только буквы, пробел, дефис)");
    if (genreExists(name)) throw PublishingException(std::format("Жанр «{}» уже есть в справочнике", name));
    repositories().genres.add(std::make_shared<Genre>(repositories().genres.nextId(), name));
    Logger::info("GENRE", std::format("Добавлен жанр «{}»", name));
}

void PublishingHousePeople::renameGenre(int id, const std::string& newName) const {
    auto genre = repositories().genres.findById(id);
    if (!util::isValidName(newName)) throw InvalidInputException("название жанра (только буквы, пробел, дефис)");
    const std::string oldName = genre->getName();
    if (util::toLowerUtf8(oldName) != util::toLowerUtf8(newName) && genreExists(newName))
        throw PublishingException(std::format("Жанр «{}» уже есть в справочнике", newName));
    genre->setName(newName);
    for (const auto& p : repositories().publications)                                                 
        if (p->getGenre() == oldName) p->setGenre(newName);
    Logger::info("GENRE", std::format("Переименован жанр id={}", id));
}

void PublishingHousePeople::removeGenre(int id) {
    auto genre = repositories().genres.findById(id);
    if (const int used = genreUsage(genre->getName()); used > 0) {
        throw PublishingException(std::format("Жанр «{}» используется в изданиях ({}), удалить его нельзя",
                                                genre->getName(), used));
    }
    repositories().genres.removeById(id);
    Logger::info("GENRE", std::format("Удалён жанр id={}", id));
}

                                               

EmployeePtr PublishingHousePeople::authenticate(const std::string& login, const std::string& password) const {
    const std::string low = util::toLowerUtf8(login);
    for (const auto& e : repositories().employees)
        if (util::toLowerUtf8(e->getLogin()) == low && e->checkPassword(password)) {
            Logger::info("AUTH", std::format("Успешный вход: employeeId={}, role={}",
                                               e->getId(), e->getPosition()));
            return e;
        }
    throw PublishingException("Неверный логин или пароль");
}

std::vector<ContractPtr> PublishingHousePeople::contractsOfEmployee(int employeeId) const {
    return repositories().contracts.findIf([employeeId](const Contract& c) { return c.getEmployeeId() == employeeId; });
}

int PublishingHousePeople::employeeIdByLogin(const std::string& login) const {
    const std::string low = util::toLowerUtf8(login);
    for (const auto& e : repositories().employees)
        if (util::toLowerUtf8(e->getLogin()) == low) return e->getId();
    return 0;
}

std::string PublishingHousePeople::employeeName(int employeeId) const {
    if (employeeId != 0 && repositories().employees.containsId(employeeId)) {
        return repositories().employees.findById(employeeId)->getFullName();
    }
    return "не указан";
}

const std::vector<std::string>& PublishingHousePeople::positions() {
    static const std::vector<std::string> list = {
        "Редактор", "Дизайнер",
        "Менеджер по договорам", "Специалист по печати", "Главный администратор", "Гость", "Ожидает назначения"};
    return list;
}

EmployeePtr PublishingHousePeople::registerEmployee(const std::string& lastName, const std::string& firstName,
                                              const std::string& middleName, const std::string& position,
                                              const std::string& login, const std::string& password) {
    validateEmployeeNameFields(lastName, firstName, middleName);
    validateEmployeePosition(position);
    validateEmployeeLogin(login, employeeIdByLogin(login) != 0);
    validateEmployeePassword(login, password);
    const std::string assignedPosition = "Гость";

    std::string full = std::format("{} {}", lastName, firstName);
    if (!middleName.empty()) full = std::format("{} {}", full, middleName);
    auto employee = std::make_shared<Employee>(repositories().employees.nextId(), login, full, assignedPosition,
                                               util::hashPassword(login, password));
    repositories().employees.add(employee);
    Logger::info("AUTH", std::format("Зарегистрирован пользователь employeeId={}, назначена роль «Гость»",
                                      employee->getId()));
    return employee;
}


void PublishingHousePeople::assignEmployeePosition(int employeeId, const std::string& position) const {
    auto employee = repositories().employees.findById(employeeId);
    if (!util::containsValue(positions(), position) || position == "Ожидает назначения") {
        throw InvalidInputException("должность (выберите действующую роль)");
    }
    employee->setPosition(position);
    Logger::info("ACCESS", std::format("Изменена роль пользователя employeeId={}, role={}",
                                        employeeId, position));
}

void PublishingHousePeople::ensureReferenceData() {
    struct Def { const char* login; const char* name; const char* position; const char* password; };
    static const std::array<Def, 3> defaults{{
        {"ivanova", "Иванова Мария Сергеевна", "Гость", "1111"},
        {"petrov", "Петров Игорь Олегович", "Менеджер по договорам", "2222"},
        {"sidorova", "Сидорова Анна Павловна", "Редактор", "3333"}}};
    for (const Def& d : defaults)                                                 
        if (employeeIdByLogin(d.login) == 0)
            repositories().employees.add(std::make_shared<Employee>(repositories().employees.nextId(), d.login, d.name,
                d.position,
                util::hashPassword(d.login, d.password)));
                                                     
    for (const auto& employee : repositories().employees) {
        if (employee->getLogin() == "ivanova" && employee->getPosition() == "Старший редактор")
            employee->setPosition("Гость");
        else if (employee->getPosition() == "Старший редактор" || employee->getPosition() == "Корректор")
            employee->setPosition("Редактор");
        else if (employee->getPosition() == "Дизайнер-верстальщик")
            employee->setPosition("Дизайнер");
    }
    if (employeeIdByLogin("admin") == 0)
        repositories().employees.add(std::make_shared<Employee>(repositories().employees.nextId(), "admin", "Главный администратор",
                                                  "Главный администратор", util::hashPassword("admin", "admin123")));
    if (repositories().genres.size() == 0)
        for (const char* g : kDefaultGenres) repositories().genres.add(std::make_shared<Genre>(repositories().genres.nextId(), g));
    for (const auto& p : repositories().publications)                                                       
        if (!genreExists(p->getGenre()))
            repositories().genres.add(std::make_shared<Genre>(repositories().genres.nextId(), p->getGenre()));
    if (repositories().printShops.size() == 0) {
        repositories().printShops.add(std::make_shared<PrintShop>(1, "Типография «Печатный двор»", "Минск",
                                                    "ул. Могилёвская, 10", 0.060, 150.0));
        repositories().printShops.add(std::make_shared<PrintShop>(2, "Полиграфцентр «Оникс»", "Гомель",
                                                    "пр. Речицкий, 24", 0.045, 120.0));
        repositories().printShops.add(std::make_shared<PrintShop>(3, "Цифровая печать «Принт-Экспресс»", "Минск",
                                                    "ул. Притыцкого, 62", 0.080, 40.0));
    }
}

                                                              

namespace {
bool isPng(const std::string& s) {
    static constexpr std::array<unsigned char, 8> signature{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    if (s.size() < 8) return false;
    for (int i = 0; i < 8; ++i)
        if (static_cast<unsigned char>(s[i]) != signature[static_cast<std::size_t>(i)]) return false;
    return true;
}
}

void PublishingHouseEditorial::setContractSignatures(int contractId, std::string authorPng,
                                            std::string employeePng) const {
    auto contract = repositories().contracts.findById(contractId);
    if ((!authorPng.empty() && !isPng(authorPng)) || (!employeePng.empty() && !isPng(employeePng)))
        throw InvalidInputException("подпись (ожидается изображение PNG)");
    const bool hasAuthorSignature = !authorPng.empty();
    const bool hasEmployeeSignature = !employeePng.empty();
    contract->setSignatures(std::move(authorPng), std::move(employeePng));
    Logger::info("CONTRACT", std::format("Обновлены подписи договора id={}; подпись автора={}, подпись сотрудника={}",
        contractId, hasAuthorSignature ? "есть" : "нет", hasEmployeeSignature ? "есть" : "нет"));
}


namespace {
std::string contractTermDescription(long daysLeft) {
    if (daysLeft >= 0) {
        return std::format("до окончания срока осталось {} дн.", daysLeft);
    }
    return std::format("срок истёк {} дн. назад", -daysLeft);
}

void appendPublicationReport(std::ostream& output, const Publication& publication) {
    if (const auto* printBook = dynamic_cast<const PrintBook*>(&publication)) {
        output << "Тип издания:           печатная книга\n";
        output << "Объём:                 " << printBook->getPageCount() << " стр.\n";
        output << "Обложка:               " << toString(printBook->getCoverType()) << "\n";
        output << "Тираж:                 " << printBook->getPrintRun() << " экз.\n";
        return;
    }
    if (const auto* eBook = dynamic_cast<const EBook*>(&publication)) {
        output << "Тип издания:           электронная книга\n";
        output << "Формат файла:          " << toString(eBook->getFormat()) << "\n";
        output << "Размер файла:          " << util::formatMoney(eBook->getFileSizeMb()) << " МБ\n";
    }
}

void appendContractConclusion(std::ostream& output, bool authorSigned,
                              bool employeeSigned, ContractStatus status, long daysLeft) {
    if (authorSigned && employeeSigned) {
        output << "Договор подписан обеими сторонами.\n";
    } else if (!authorSigned && !employeeSigned) {
        output << "Договор ещё не подписан ни одной из сторон.\n";
    } else {
        output << "Ожидается подпись: " << (authorSigned ? "издательства" : "автора") << ".\n";
    }
    if (status == ContractStatus::Expired || daysLeft < 0) {
        output << "Внимание: срок действия договора закончился.\n";
    } else if (daysLeft <= 90) {
        output << "Внимание: срок действия договора скоро закончится.\n";
    }
}
}

std::string PublishingHouseCatalog::buildContractReport(int contractId, const std::string& today,
                                                 const std::string& preparedBy) const {
    auto c = repositories().contracts.findById(contractId);
    const Author& a = *c->getAuthor();
    const Publication& p = *c->getPublication();
    const std::string bar(64, '=');
    const std::string thin(64, '-');

    std::string who = "не указан";
    if (c->getEmployeeId() != 0 && repositories().employees.containsId(c->getEmployeeId())) {
        const auto employee = repositories().employees.findById(c->getEmployeeId());
        who = std::format("{} ({})", employee->getFullName(), employee->getPosition());
    }
    const auto authorPubs = std::ranges::count_if(repositories().publications,
                                                  [&a](const PublicationPtr& publication) {
                                                      return publication->getAuthorId() == a.getId();
                                                  });
    const auto authorContracts = std::ranges::count_if(repositories().contracts,
                                                       [&a](const ContractPtr& contract) {
                                                           return contract->getAuthor()->getId() == a.getId();
                                                       });

    const long left = util::daysBetween(today, c->getExpiryDate());
    const long total = util::daysBetween(c->getSignDate(), c->getExpiryDate());
    const std::string termState = contractTermDescription(left);

    std::ostringstream os;
    os << bar << "\n";
    os << "ОТЧЁТ ПО АВТОРСКОМУ ДОГОВОРУ № " << c->getId() << "\n";
    os << "Книжное издательство\n";
    os << bar << "\n";
    os << "Дата формирования отчёта: " << util::isoToRu(today) << "\n";
    os << "Отчёт сформировал: " << preparedBy << "\n\n";

    os << "1. ОБЩИЕ СВЕДЕНИЯ О ДОГОВОРЕ\n" << thin << "\n";
    os << "Номер договора:        " << c->getId() << "\n";
    os << "Статус:                " << toString(c->getStatus()) << "\n";
    os << "Дата подписания:       " << util::isoToRu(c->getSignDate()) << "\n";
    os << "Действует до:          " << util::isoToRu(c->getExpiryDate()) << " (всего " << total
       << " дн.; " << termState << ")\n";
    os << "Договор заключил:      " << who << "\n\n";

    os << "2. АВТОР\n" << thin << "\n";
    os << "ФИО:                   " << a.getFullName() << "\n";
    os << "Email:                 " << (a.getEmail().empty() ? "не указан" : a.getEmail()) << "\n";
    os << "Телефон:               " << (a.getPhone().empty() ? "не указан" : a.getPhone()) << "\n";
    os << "Изданий автора:        " << authorPubs << "\n";
    os << "Договоров автора:      " << authorContracts << "\n\n";

    os << "3. ИЗДАНИЕ\n" << thin << "\n";
    os << "Название:              " << p.getTitle() << "\n";
    os << "Жанр:                  " << p.getGenre() << "\n";
    os << "Год издания:           " << p.getYear() << "\n";
    appendPublicationReport(os, p);
    os << "Себестоимость:         " << util::formatMoney(p.calculateCost()) << " BYN\n";
    os << "Срок производства:     " << p.productionDays() << " дн.\n\n";

    os << "4. УСЛОВИЯ ОПЛАТЫ\n" << thin << "\n";
    os << "Роялти автора:         " << util::formatMoney(c->getRoyaltyPercent()) << " %\n";
    os << "С каждых 1 000,00 BYN выручки автор получает "
       << util::formatMoney(c->calculateRoyalty(1000.0)) << " BYN.\n";
    os << "Пример: при выручке 10 000,00 BYN гонорар автора составит "
       << util::formatMoney(c->calculateRoyalty(10000.0)) << " BYN.\n\n";

    os << "5. ПОДПИСИ СТОРОН\n" << thin << "\n";
    os << "Подпись автора:        " << (c->hasAuthorSignature() ? "поставлена" : "отсутствует") << "\n";
    os << "Подпись издательства:  " << (c->hasEmployeeSignature() ? "поставлена" : "отсутствует") << "\n\n";

    os << "6. ЗАКЛЮЧЕНИЕ\n" << thin << "\n";
    appendContractConclusion(os, c->hasAuthorSignature(), c->hasEmployeeSignature(),
                             c->getStatus(), left);
    os << bar << "\n";
    return os.str();
}
