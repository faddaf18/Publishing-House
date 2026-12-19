                                                                              
                                                                         
#include <algorithm>
#include <array>
#include <sstream>
#include <utility>
#include "EBook.h"
#include "Exceptions.h"
#include "PrintBook.h"
#include "PublishingHouse.h"
#include "Utils.h"

                                           

void PublishingHouse::updateAuthor(int id, const Author& data) {
    auto author = authors_.findById(id);
    Author updated = *author;                                                               
    updated.setName(data.getLastName(), data.getFirstName(), data.getMiddleName());
    updated.setContacts(data.getEmail(), data.getPhone());
    *author = updated;
}

std::pair<int, int> PublishingHouse::authorDependencies(int authorId) const {
    authors_.findById(authorId);
    int pubs = 0, contracts = 0;
    for (const auto& p : publications_) if (p->getAuthorId() == authorId) ++pubs;
    for (const auto& c : contracts_) if (c->getAuthor()->getId() == authorId) ++contracts;
    return {pubs, contracts};
}

void PublishingHouse::removeAuthor(int id) {
    authors_.findById(id);
    std::vector<int> pubIds;
    for (const auto& p : publications_) if (p->getAuthorId() == id) pubIds.push_back(p->getId());
    for (int pid : pubIds) removePublication(pid);                                                   
    authors_.removeById(id);
}

                                                      

namespace {
const std::array<const char*, 9> kDefaultGenres{"Роман", "Проза", "Детектив", "Фантастика", "Поэзия",
                                                   "Детская литература", "Научно-популярная", "История",
                                                   "Учебник"};
}

bool PublishingHouse::genreExists(const std::string& name) const {
    const std::string low = util::toLowerUtf8(name);
    for (const auto& g : genres_)
        if (util::toLowerUtf8(g->getName()) == low) return true;
    return false;
}

int PublishingHouse::genreUsage(const std::string& genre) const {
    int n = 0;
    for (const auto& p : publications_) if (p->getGenre() == genre) ++n;
    return n;
}

void PublishingHouse::addGenre(const std::string& name) {
    if (!util::isValidName(name)) throw InvalidInputException("название жанра (только буквы, пробел, дефис)");
    if (genreExists(name)) throw PublishingException("Жанр «" + name + "» уже есть в справочнике");
    genres_.add(std::make_shared<Genre>(genres_.nextId(), name));
}

void PublishingHouse::renameGenre(int id, const std::string& newName) {
    auto genre = genres_.findById(id);
    if (!util::isValidName(newName)) throw InvalidInputException("название жанра (только буквы, пробел, дефис)");
    const std::string oldName = genre->getName();
    if (util::toLowerUtf8(oldName) != util::toLowerUtf8(newName) && genreExists(newName))
        throw PublishingException("Жанр «" + newName + "» уже есть в справочнике");
    genre->setName(newName);
    for (const auto& p : publications_)                                                 
        if (p->getGenre() == oldName) p->setGenre(newName);
}

void PublishingHouse::removeGenre(int id) {
    auto genre = genres_.findById(id);
    const int used = genreUsage(genre->getName());
    if (used > 0)
        throw PublishingException("Жанр «" + genre->getName() + "» используется в изданиях (" +
                                  std::to_string(used) + "), удалить его нельзя");
    genres_.removeById(id);
}

                                               

EmployeePtr PublishingHouse::authenticate(const std::string& login, const std::string& password) const {
    const std::string low = util::toLowerUtf8(login);
    for (const auto& e : employees_)
        if (util::toLowerUtf8(e->getLogin()) == low && e->checkPassword(password)) {
            return e;
        }
    throw PublishingException("Неверный логин или пароль");
}

std::vector<ContractPtr> PublishingHouse::contractsOfEmployee(int employeeId) const {
    return contracts_.findIf([employeeId](const Contract& c) { return c.getEmployeeId() == employeeId; });
}

int PublishingHouse::employeeIdByLogin(const std::string& login) const {
    const std::string low = util::toLowerUtf8(login);
    for (const auto& e : employees_)
        if (util::toLowerUtf8(e->getLogin()) == low) return e->getId();
    return 0;
}

std::string PublishingHouse::employeeName(int employeeId) const {
    if (employeeId != 0) {
        try { return employees_.findById(employeeId)->getFullName(); }
        catch (const ObjectNotFoundException&) {}
    }
    return "не указан";
}

const std::vector<std::string>& PublishingHouse::positions() {
    static const std::vector<std::string> list = {
        "Редактор", "Дизайнер",
        "Менеджер по договорам", "Специалист по печати", "Главный администратор", "Гость", "Ожидает назначения"};
    return list;
}

EmployeePtr PublishingHouse::registerEmployee(const std::string& lastName, const std::string& firstName,
                                              const std::string& middleName, const std::string& position,
                                              const std::string& login, const std::string& password) {
    if (!util::isValidName(lastName)) throw InvalidInputException("Фамилия");
    if (!util::isValidName(firstName)) throw InvalidInputException("Имя");
    if (!middleName.empty() && !util::isValidName(middleName)) throw InvalidInputException("Отчество");
    const auto& availablePositions = positions();
    if (std::find(availablePositions.begin(), availablePositions.end(), position) == availablePositions.end())
        throw InvalidInputException("должность (значение не поддерживается)");
    const std::string assignedPosition = "Гость";
    if (!util::isValidLogin(login) || login.size() < 3)
        throw InvalidInputException("логин (3–30 символов: буквы любого алфавита, цифры, точка, дефис, подчёркивание)");
    if (employeeIdByLogin(login) != 0) throw PublishingException("Логин «" + login + "» уже занят");
    bool hasLetter = false, hasDigit = false;
    for (char c : password) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) hasLetter = true;
        if (c >= '0' && c <= '9') hasDigit = true;
    }
    if (password.size() < 6 || password.size() > 50 || !hasLetter || !hasDigit)
        throw InvalidInputException("пароль (не короче 6 символов, должны быть буквы и цифры)");
    if (util::toLowerUtf8(password) == util::toLowerUtf8(login))
        throw InvalidInputException("пароль (не должен совпадать с логином)");

    std::string full = lastName + " " + firstName;
    if (!middleName.empty()) full += " " + middleName;
    auto employee = std::make_shared<Employee>(employees_.nextId(), login, full, assignedPosition,
                                               util::hashPassword(login, password));
    employees_.add(employee);
    return employee;
}


void PublishingHouse::assignEmployeePosition(int employeeId, const std::string& position) {
    auto employee = employees_.findById(employeeId);
    const auto& list = positions();
    if (std::find(list.begin(), list.end(), position) == list.end() || position == "Ожидает назначения")
        throw InvalidInputException("должность (выберите действующую роль)");
    employee->setPosition(position);
}

void PublishingHouse::ensureReferenceData() {
    struct Def { const char* login; const char* name; const char* position; const char* password; };
    static const std::array<Def, 3> defaults{{
        {"ivanova", "Иванова Мария Сергеевна", "Гость", "1111"},
        {"petrov", "Петров Игорь Олегович", "Менеджер по договорам", "2222"},
        {"sidorova", "Сидорова Анна Павловна", "Редактор", "3333"}}};
    for (const Def& d : defaults)                                                 
        if (employeeIdByLogin(d.login) == 0)
            employees_.add(std::make_shared<Employee>(employees_.nextId(), d.login, d.name,
                d.position,
                util::hashPassword(d.login, d.password)));
                                                     
    for (const auto& employee : employees_) {
        if (employee->getLogin() == "ivanova" && employee->getPosition() == "Старший редактор")
            employee->setPosition("Гость");
        else if (employee->getPosition() == "Старший редактор" || employee->getPosition() == "Корректор")
            employee->setPosition("Редактор");
        else if (employee->getPosition() == "Дизайнер-верстальщик")
            employee->setPosition("Дизайнер");
    }
    if (employeeIdByLogin("admin") == 0)
        employees_.add(std::make_shared<Employee>(employees_.nextId(), "admin", "Главный администратор",
                                                  "Главный администратор", util::hashPassword("admin", "admin123")));
    if (genres_.size() == 0)
        for (const char* g : kDefaultGenres) genres_.add(std::make_shared<Genre>(genres_.nextId(), g));
    for (const auto& p : publications_)                                                       
        if (!genreExists(p->getGenre()))
            genres_.add(std::make_shared<Genre>(genres_.nextId(), p->getGenre()));
    if (printShops_.size() == 0) {
        printShops_.add(std::make_shared<PrintShop>(1, "Типография «Печатный двор»", "Минск",
                                                    "ул. Могилёвская, 10", 0.060, 150.0));
        printShops_.add(std::make_shared<PrintShop>(2, "Полиграфцентр «Оникс»", "Гомель",
                                                    "пр. Речицкий, 24", 0.045, 120.0));
        printShops_.add(std::make_shared<PrintShop>(3, "Цифровая печать «Принт-Экспресс»", "Минск",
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

void PublishingHouse::setContractSignatures(int contractId, std::string authorPng,
                                            std::string employeePng) {
    auto contract = contracts_.findById(contractId);
    if ((!authorPng.empty() && !isPng(authorPng)) || (!employeePng.empty() && !isPng(employeePng)))
        throw InvalidInputException("подпись (ожидается изображение PNG)");
    contract->setSignatures(std::move(authorPng), std::move(employeePng));
}

std::string PublishingHouse::buildContractReport(int contractId, const std::string& today,
                                                 const std::string& preparedBy) const {
    auto c = contracts_.findById(contractId);
    const Author& a = *c->getAuthor();
    const Publication& p = *c->getPublication();
    const std::string bar(64, '=');
    const std::string thin(64, '-');

    std::string who = "не указан";
    if (c->getEmployeeId() != 0) {
        try {
            auto e = employees_.findById(c->getEmployeeId());
            who = e->getFullName() + " (" + e->getPosition() + ")";
        } catch (const ObjectNotFoundException&) {}
    }
    const auto authorPubs = std::count_if(publications_.begin(), publications_.end(),
                                          [&a](const PublicationPtr& publication) {
                                              return publication->getAuthorId() == a.getId();
                                          });
    const auto authorContracts = std::count_if(contracts_.begin(), contracts_.end(),
                                               [&a](const ContractPtr& contract) {
                                                   return contract->getAuthor()->getId() == a.getId();
                                               });

    const long left = util::daysBetween(today, c->getExpiryDate());
    const long total = util::daysBetween(c->getSignDate(), c->getExpiryDate());
    std::string termState = left >= 0 ? "до окончания срока осталось " + std::to_string(left) + " дн."
                                      : "срок истёк " + std::to_string(-left) + " дн. назад";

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
    if (auto pb = dynamic_cast<const PrintBook*>(&p)) {
        os << "Тип издания:           печатная книга\n";
        os << "Объём:                 " << pb->getPageCount() << " стр.\n";
        os << "Обложка:               " << toString(pb->getCoverType()) << "\n";
        os << "Тираж:                 " << pb->getPrintRun() << " экз.\n";
    } else if (auto eb = dynamic_cast<const EBook*>(&p)) {
        os << "Тип издания:           электронная книга\n";
        os << "Формат файла:          " << toString(eb->getFormat()) << "\n";
        os << "Размер файла:          " << util::formatMoney(eb->getFileSizeMb()) << " МБ\n";
    }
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
    if (c->hasAuthorSignature() && c->hasEmployeeSignature())
        os << "Договор подписан обеими сторонами.\n";
    else if (!c->hasAuthorSignature() && !c->hasEmployeeSignature())
        os << "Договор ещё не подписан ни одной из сторон.\n";
    else
        os << "Ожидается подпись: " << (c->hasAuthorSignature() ? "издательства" : "автора") << ".\n";
    if (c->getStatus() == ContractStatus::Expired || left < 0)
        os << "Внимание: срок действия договора закончился.\n";
    else if (left <= 90)
        os << "Внимание: срок действия договора скоро закончится.\n";
    os << bar << "\n";
    return os.str();
}
