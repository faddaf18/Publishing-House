// Автоматические проверки ядра (без Qt). Сборка: cmake -B build -DBUILD_TESTS=ON
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <utility>
#include "core/EBook.h"
#include "core/FileStorage.h"
#include "core/PrintBook.h"
#include "core/PublishingHouse.h"
#include "core/Utils.h"

static int total = 0, passed = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        ++total;                                                                 \
        if (cond) ++passed;                                                      \
        else std::cout << "НЕ ПРОЙДЕНО (строка " << __LINE__ << "): " #cond "\n"; \
    } while (0)

template <typename Ex, typename F>
static bool throwsEx(F f) {
    try { f(); } catch (const Ex&) { return true; } catch (...) { return false; }
    return false;
}

static bool near(double a, double b) { return std::abs(a - b) < 0.005; }   // деньги: допуск в полкопейки

static std::vector<int> ids(const std::vector<PublicationPtr>& v) {
    std::vector<int> r;
    for (const auto& p : v) r.push_back(p->getId());
    return r;
}
static std::vector<int> contractIds(const Repository<Contract>& repo) {
    std::vector<int> r;
    for (const auto& c : repo) r.push_back(c->getId());
    return r;
}

int main() {
    using namespace util;
    // --- проверка допустимых символов ---
    CHECK(isValidName("Иванов") && isValidName("Анна-Мария") && isValidName("О'Коннор"));
    CHECK(!isValidName("Иван!") && !isValidName("Ив:ан") && !isValidName("Иван1"));
    CHECK(!isValidName("-Иван") && !isValidName("Иван-") && !isValidName("Иван  Петров"));
    CHECK(!isValidName("") && !isValidName("日本"));

    PublishingHouse h;
    h.loadSampleData();
    CHECK(h.authors().size() == 3 && h.publications().size() == 5 && h.contracts().size() == 4);

    // --- расчёт себестоимости и сроков ---
    CHECK(near(h.findPublication(1)->calculateCost(), 31280.0) && h.findPublication(1)->productionDays() == 25);
    CHECK(near(h.findPublication(2)->calculateCost(), 12780.0) && h.findPublication(2)->productionDays() == 18);
    CHECK(near(h.findPublication(3)->calculateCost(), 30200.0) && h.findPublication(3)->productionDays() == 29);
    CHECK(near(h.findPublication(4)->calculateCost(), 264.0) && h.findPublication(4)->productionDays() == 7);
    CHECK(near(h.findPublication(5)->calculateCost(), 520.0) && h.findPublication(5)->productionDays() == 8);

    // --- гонорар ---
    CHECK(near(h.calculateRoyalty(1, 10000.0), 1200.0));
    CHECK(near(h.calculateRoyalty(2, 5000.0), 500.0));
    CHECK(near(h.calculateRoyalty(3, 2000.0), 160.0));
    CHECK(near(h.calculateRoyalty(1, 10000.0), 1200.0) && near(h.calculateRoyalty(2, 10000.0), 1000.0) &&
          near(h.calculateRoyalty(3, 10000.0), 800.0));
    CHECK(throwsEx<ContractExpiredException>([&] { h.calculateRoyalty(4, 1000.0); }));
    CHECK(throwsEx<InvalidInputException>([&] { h.calculateRoyalty(1, -1.0); }));

    // --- поиск ---
    CHECK(h.searchByTitle("ТИХИЙ").size() == 1);
    CHECK(h.searchByTitle("c++").size() == 1);
    CHECK(h.filterByGenre("Роман").size() == 1 && h.filterByGenre("Детектив").size() == 1);
    CHECK(h.searchAuthors("смирн").size() == 1);
    CHECK(h.searchAuthors("АЛЕКСЕЙ иванов").size() == 1);
    CHECK(h.searchAuthors("").size() == 3 && h.searchAuthors("яяя").empty());

    // --- сортировка изданий ---
    h.sortPublications(PublicationSortKey::Year, true);
    CHECK((ids(h.publications().getAll()) == std::vector<int>{2, 5, 1, 3, 4}));
    h.sortPublications(PublicationSortKey::Cost, false);
    CHECK((ids(h.publications().getAll()) == std::vector<int>{1, 3, 2, 5, 4}));
    h.sortPublications(PublicationSortKey::Title, true);
    CHECK((ids(h.publications().getAll()) == std::vector<int>{4, 2, 5, 3, 1}));
    h.sortPublications(PublicationSortKey::Author, true);
    CHECK((ids(h.publications().getAll()) == std::vector<int>{1, 2, 5, 3, 4}));
    h.sortPublications(PublicationSortKey::Genre, true);
    CHECK((ids(h.publications().getAll()) == std::vector<int>{4, 3, 2, 1, 5}));
    h.sortPublications(PublicationSortKey::Year, false);
    CHECK((ids(h.publications().getAll()) == std::vector<int>{4, 3, 1, 5, 2}));
    h.sortPublications(PublicationSortKey::Days, true);
    CHECK((ids(h.publications().getAll()) == std::vector<int>{4, 5, 2, 1, 3}));
    h.sortPublications(PublicationSortKey::Id, true);
    CHECK((ids(h.publications().getAll()) == std::vector<int>{1, 2, 3, 4, 5}));

    // --- сортировка договоров ---
    h.sortContracts(ContractSortKey::Royalty, false);
    CHECK((contractIds(h.contracts()) == std::vector<int>{4, 1, 2, 3}));
    h.sortContracts(ContractSortKey::SignDate, true);
    CHECK((contractIds(h.contracts()) == std::vector<int>{4, 1, 2, 3}));
    h.sortContracts(ContractSortKey::AuthorName, true);
    CHECK((contractIds(h.contracts()) == std::vector<int>{1, 4, 2, 3}));
    h.sortContracts(ContractSortKey::ExpiryDate, true);
    CHECK((contractIds(h.contracts()) == std::vector<int>{4, 2, 3, 1}));
    h.sortContracts(ContractSortKey::Status, true);
    CHECK((contractIds(h.contracts()) == std::vector<int>{2, 1, 3, 4}));
    h.sortContracts(ContractSortKey::Id, true);

    // --- договоры: изменение, удаление, статусы ---
    h.updateContract(1, 3, 5, 20.0, "2025-01-01", "2027-01-01");
    auto c = h.contracts().findById(1);
    CHECK(c->getAuthor()->getId() == 3 && c->getPublication()->getId() == 5 && c->getRoyaltyPercent() == 20.0);
    CHECK(throwsEx<PublishingException>([&] { h.updateContract(1, 1, 5, 20, "2025-01-01", "2027-01-01"); }));
    CHECK(throwsEx<InvalidInputException>([&] { h.updateContract(1, 3, 5, 20, "2025-01-01", "2024-01-01"); }));
    CHECK(c->getAuthor()->getId() == 3);   // после ошибки договор не изменился
    CHECK(throwsEx<ContractExpiredException>([&] { h.changeContractStatus(4, ContractStatus::Active); }));
    h.changeContractStatus(2, ContractStatus::Terminated);
    CHECK(h.contracts().findById(2)->getStatus() == ContractStatus::Terminated);
    h.removeContract(2);
    CHECK(h.contracts().size() == 3);
    CHECK(throwsEx<ObjectNotFoundException>([&] { h.removeContract(2); }));

    // --- добавление и проверки данных ---
    CHECK(throwsEx<InvalidInputException>([&] { h.addAuthor(Author(0, "Иван!", "Пётр", "", "", "")); }));
    CHECK(throwsEx<InvalidInputException>([&] {
        h.addPublication(std::make_shared<PrintBook>(0, "Книга", "Жанр1", 2020, 1, 10, CoverType::Soft, 10)); }));
    CHECK(throwsEx<ObjectNotFoundException>([&] {
        h.addPublication(std::make_shared<PrintBook>(0, "Книга", "Роман", 2020, 99, 10, CoverType::Soft, 10)); }));
    CHECK(throwsEx<InvalidInputException>([&] {
        h.addPublication(std::make_shared<EBook>(0, "Книга", "Роман", 2020, 1, 0.0, EBookFormat::PDF)); }));

    // --- удаление издания вместе с договорами ---
    h.removePublication(5);
    CHECK(h.publications().size() == 4);
    bool hasContractForRemoved = false;
    for (const auto& ct : h.contracts()) if (ct->getPublication()->getId() == 5) hasContractForRemoved = true;
    CHECK(!hasContractForRemoved);

    // --- сохранение и загрузка ---
    PublishingHouse src;
    src.loadSampleData();
    const std::string dir = (std::filesystem::temp_directory_path() / "ph_core_tests").string();
    FileStorage fs(dir);
    src.saveAll(fs);
    PublishingHouse dst;
    dst.loadAll(fs);
    CHECK(dst.authors().size() == 3 && dst.publications().size() == 5 && dst.contracts().size() == 4);
    CHECK(dst.authors().getAll()[1]->getMiddleName() == "Викторовна");
    CHECK(dst.contracts().getAll()[3]->getStatus() == ContractStatus::Expired);
    CHECK(dst.contracts().getAll()[0]->getPublication()->getTitle() == "Тихий берег");

    // --- повреждённый файл: данные в памяти не меняются ---
    { std::ofstream o(dir + "/authors.txt"); o << "garbage\n"; }
    CHECK(throwsEx<FileCorruptedException>([&] { dst.loadAll(fs); }));
    CHECK(dst.publications().size() == 5);
    src.saveAll(fs);
    { std::ofstream o(dir + "/contracts.txt"); o << "1 99 99 10 \"2022-01-01\" \"2030-01-01\" 1\n"; }
    CHECK(throwsEx<FileCorruptedException>([&] { dst.loadAll(fs); }));   // ссылка на несуществующего автора
    std::filesystem::remove_all(dir);


    // ================= новые возможности =================
    // --- хеш пароля, телефон, email, даты, деньги ---
    CHECK(sha256Hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(sha256Hex("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    bool phonesOk = true;
    for (const char* ph : {"+375291234567", "80291234567", "291234567", "375 (29) 123-45-67", "29-123-45-67"})
        phonesOk = phonesOk && normalizePhone(ph) == "+375 29 123-45-67";
    CHECK(phonesOk);
    CHECK(normalizePhone("123").empty() && normalizePhone("12a456789").empty());
    CHECK(isValidEmail("ivan@mail.by") && !isValidEmail("ivan@@mail.by") && !isValidEmail("ivan@mail"));
    CHECK(daysBetween("2026-11-27", "2026-11-28") == 1 && daysBetween("2024-01-01", "2025-01-01") == 366);
    CHECK(formatMoney(1200) == "1 200,00" && formatMoney(264) == "264,00");

    PublishingHouse n;
    n.loadSampleData();

    // --- телефон автора всегда в одном формате ---
    n.addAuthor(Author(0, "Орлов", "Пётр", "", "orlov@example.by", "80291234567"));
    CHECK(n.authors().getAll().back()->getPhone() == "+375 29 123-45-67");
    n.addAuthor(Author(0, "Волкова", "Мария", "", "", "375 (44) 765-43-21"));
    CHECK(n.authors().getAll().back()->getPhone() == "+375 44 765-43-21");
    CHECK(throwsEx<InvalidInputException>([&] { n.addAuthor(Author(0, "Белов", "Иван", "", "", "123")); }));
    CHECK(throwsEx<InvalidInputException>([&] { n.addAuthor(Author(0, "Белов", "Иван", "", "bad@mail", "")); }));
    CHECK(Author(5, "А", "Б", "", "", "291112233").getPhone() == "+375 29 111-22-33");

    // --- изменение автора ---
    n.updateAuthor(1, Author(0, "Иванов", "Алексей", "Петрович", "new@example.by", "+375 29 000-11-22"));
    CHECK(n.authors().findById(1)->getFullName() == "Иванов Алексей Петрович");
    CHECK(throwsEx<InvalidInputException>([&] { n.updateAuthor(1, Author(0, "Иван!", "А", "", "", "")); }));
    CHECK(n.authors().findById(1)->getFullName() == "Иванов Алексей Петрович");   // не изменился

    // --- удаление автора: вместе с изданиями и договорами ---
    CHECK(n.authorDependencies(2) == std::make_pair(2, 2));
    n.removeAuthor(2);
    CHECK(throwsEx<ObjectNotFoundException>([&] { n.authors().findById(2); }));
    CHECK(n.publications().size() == 3 && n.contracts().size() == 2);
    for (const auto& ct : n.contracts()) CHECK(ct->getAuthor()->getId() != 2);

    // --- справочник жанров ---
    n.loadSampleData();
    const size_t genresBefore = n.genres().size();
    n.addGenre("Приключения");
    CHECK(n.genres().size() == genresBefore + 1 && n.genreExists("приключения"));
    CHECK(throwsEx<PublishingException>([&] { n.addGenre("роман"); }));          // дубликат без учёта регистра
    CHECK(throwsEx<InvalidInputException>([&] { n.addGenre("Жанр1"); }));
    CHECK(throwsEx<InvalidInputException>([&] {
        n.addPublication(std::make_shared<EBook>(0, "Книга", "Несуществующий", 2020, 1, 1.0, EBookFormat::PDF)); }));
    int romanId = 0;
    for (const auto& g : n.genres()) if (g->getName() == "Роман") romanId = g->getId();
    CHECK(throwsEx<PublishingException>([&] { n.removeGenre(romanId); }));        // жанр используется
    n.renameGenre(romanId, "Роман-эпопея");
    CHECK(n.findPublication(1)->getGenre() == "Роман-эпопея" && n.genreUsage("Роман") == 0);
    int adventureId = 0;
    for (const auto& g : n.genres()) if (g->getName() == "Приключения") adventureId = g->getId();
    n.removeGenre(adventureId);
    CHECK(!n.genreExists("Приключения"));

    // --- сотрудники: вход и «мои договоры» ---
    CHECK(n.authenticate("ivanova", "1111")->getFullName() == "Иванова Мария Сергеевна");
    CHECK(n.authenticate("IVANOVA", "1111")->getId() == 1);
    CHECK(throwsEx<PublishingException>([&] { n.authenticate("ivanova", "0000"); }));
    CHECK(throwsEx<PublishingException>([&] { n.authenticate("nobody", "1111"); }));
    CHECK(n.contractsOfEmployee(1).size() == 2 && n.contractsOfEmployee(2).size() == 1);
    Contract& fresh = n.signContract(1, 2, 9.0, "2026-01-01", "2030-01-01", 2);
    CHECK(fresh.getEmployeeId() == 2 && n.contractsOfEmployee(2).size() == 2);
    CHECK(throwsEx<ObjectNotFoundException>([&] { n.signContract(1, 2, 9.0, "2026-01-01", "2030-01-01", 99); }));

    // --- подписи ---
    const std::string fakePng = std::string("\x89PNG\r\n\x1a\n", 8) + std::string("\x00\x01\x02\xff data", 9);
    n.setContractSignatures(1, fakePng, "");
    CHECK(n.contracts().findById(1)->hasAuthorSignature() && !n.contracts().findById(1)->hasEmployeeSignature());
    CHECK(throwsEx<InvalidInputException>([&] { n.setContractSignatures(1, "not an image", ""); }));
    n.setContractSignatures(2, fakePng, fakePng + "2");

    // --- отчёт по договору ---
    const std::string report = n.buildContractReport(1, "2026-11-27", "Иванова Мария Сергеевна");
    CHECK(report.find("ОТЧЁТ ПО АВТОРСКОМУ ДОГОВОРУ № 1") != std::string::npos);
    CHECK(report.find("Иванов Алексей Сергеевич") != std::string::npos);
    CHECK(report.find("Тихий берег") != std::string::npos);
    CHECK(report.find("1 200,00 BYN") != std::string::npos);                       // 12 % от 10 000
    CHECK(report.find("31 280,00 BYN") != std::string::npos);                      // себестоимость
    CHECK(report.find("Иванова Мария Сергеевна (Гость)") != std::string::npos);
    CHECK(report.find("Ожидается подпись: издательства") != std::string::npos);
    CHECK(n.buildContractReport(2, "2026-11-27", "x").find("подписан обеими сторонами") != std::string::npos);
    CHECK(n.buildContractReport(4, "2026-11-27", "x").find("срок истёк") != std::string::npos);

    // --- сохранение: папка с кириллицей, подписи, сотрудники, жанры ---
    const auto cyr = std::filesystem::temp_directory_path() / u8"ph_тест_данные";
    const std::string cyrDir(reinterpret_cast<const char*>(cyr.u8string().c_str()));
    FileStorage fs2(cyrDir);
    n.saveAll(fs2);
    CHECK(fs2.hasData());
    PublishingHouse m;
    m.loadAll(fs2);
    CHECK(m.employees().size() == 4 && m.genres().size() == n.genres().size());
    CHECK(m.contracts().findById(1)->getAuthorSignature() == fakePng);
    CHECK(m.contracts().findById(2)->getEmployeeSignature() == fakePng + "2");
    CHECK(!m.contracts().findById(3)->hasAuthorSignature());
    CHECK(m.contracts().findById(5)->getEmployeeId() == 2);
    CHECK(m.authenticate("petrov", "2222")->getId() == 2);
    n.setContractSignatures(1, "", "");   // очистка подписи удаляет файл при следующем сохранении
    n.saveAll(fs2);
    m.loadAll(fs2);
    CHECK(!m.contracts().findById(1)->hasAuthorSignature());

    // --- файлы старой версии: нет сотрудников, жанров и поля employeeId ---
    std::filesystem::remove(cyr / "employees.txt");
    std::filesystem::remove(cyr / "genres.txt");
    for (const char* f : {"print_shops.txt", "print_requests.txt", "print_history.txt", "catalog.txt", "catalog_orders.txt"})
        std::filesystem::remove(cyr / f);   // в старых версиях этих файлов не было
    { std::ofstream o(cyr / "contracts.txt");
      o << "1 1 1 12 \"2022-02-01\" \"2030-02-01\" 2\n"; }
    PublishingHouse oldHouse;
    oldHouse.loadAll(fs2);
    CHECK(oldHouse.employees().size() == 4 && oldHouse.genres().size() >= 9);
    CHECK(oldHouse.contracts().size() == 1 && oldHouse.contracts().findById(1)->getEmployeeId() == 0);
    CHECK(oldHouse.genreExists("Роман-эпопея"));   // жанр изданий из старых данных попал в справочник
    std::filesystem::remove_all(cyr);


    // ================= регистрация, печать, отчёты =================
    CHECK(addDays("2026-12-04", 30) == "2027-01-03" && addDays("2024-02-28", 1) == "2024-02-29" &&
          addDays("2026-01-01", -1) == "2025-12-31");
    CHECK(htmlEscape("a<b>&\"c\"") == "a&lt;b&gt;&amp;&quot;c&quot;");

    PublishingHouse z;
    z.loadSampleData();

    // --- регистрация сотрудника ---
    auto reg = z.registerEmployee("Новикова", "Ольга", "Петровна", "Редактор", "novikova", "abc12345");
    CHECK(reg->getId() == 5 && reg->getFullName() == "Новикова Ольга Петровна" && reg->getPosition() == "Гость");
    CHECK(z.authenticate("novikova", "abc12345")->getId() == 5);
    z.assignEmployeePosition(reg->getId(), "Редактор");
    CHECK(z.authenticate("novikova", "abc12345")->getId() == 5);
    CHECK(throwsEx<PublishingException>([&] { z.authenticate("novikova", "wrong111"); }));
    CHECK(throwsEx<PublishingException>([&] {
        z.registerEmployee("Иванова", "Мария", "", "Редактор", "IVANOVA", "abc12345"); }));        // логин занят
    CHECK(throwsEx<InvalidInputException>([&] { z.registerEmployee("Ив!", "М", "", "Редактор", "newuser", "abc12345"); }));
    CHECK(throwsEx<InvalidInputException>([&] { z.registerEmployee("Иванова", "М", "", "Директор", "newuser", "abc12345"); }));
    CHECK(throwsEx<InvalidInputException>([&] { z.registerEmployee("Иванова", "М", "", "Редактор", "ab", "abc12345"); }));
    CHECK(throwsEx<InvalidInputException>([&] { z.registerEmployee("Иванова", "М", "", "Редактор", "newuser", "ab12"); }));
    CHECK(throwsEx<InvalidInputException>([&] { z.registerEmployee("Иванова", "М", "", "Редактор", "newuser", "onlyletters"); }));
    CHECK(throwsEx<InvalidInputException>([&] { z.registerEmployee("Иванова", "М", "", "Редактор", "newuser", "12345678"); }));
    z.loadSampleData();   // зарегистрированный сотрудник не пропадает при загрузке примеров
    CHECK(z.employees().size() == 5 && z.employeeIdByLogin("novikova") == 5);

    // --- типографии ---
    CHECK(z.printShops().size() == 3);
    z.addPrintShop("Типография «Север»", "Витебск", "ул. Ленина, 5", 0.05, 100.0);
    CHECK(z.printShops().size() == 4);
    CHECK(throwsEx<InvalidInputException>([&] { z.addPrintShop("Т", "Минск", "ул. 1", 0.05, 0); }));
    CHECK(throwsEx<InvalidInputException>([&] { z.addPrintShop("Типография", "Минск1", "ул. 1", 0.05, 0); }));
    CHECK(throwsEx<InvalidInputException>([&] { z.addPrintShop("Типография", "Минск", "ул. 1", 0.0, 0); }));
    z.updatePrintShop(4, "Типография «Север-2»", "Витебск", "ул. Ленина, 5", 0.055, 90.0);
    CHECK(z.printShops().findById(4)->getName() == "Типография «Север-2»");
    CHECK(throwsEx<PublishingException>([&] { z.removePrintShop(1); }));           // по ней есть заявки
    z.removePrintShop(4);
    CHECK(z.printShops().size() == 3);

    // --- примеры заявок: сметы, затраты, сроки, статусы ---
    CHECK(z.printRequests().size() == 5);
    CHECK(near(z.printEstimate(1), 79770.0) && near(z.printSpent(1), 27798.0));
    CHECK(z.printRequests().findById(1)->getStatus() == PrintStatus::Printing &&
          z.printRequests().findById(1)->progressPercent() == 40);
    CHECK(near(z.printEstimate(2), 67478.0) && near(z.printSpent(2), 67478.0));      // завершена: затрачено = смета
    CHECK(z.printRequests().findById(2)->getStatus() == PrintStatus::Ready);
    CHECK(near(z.printEstimate(3), 24760.0) && near(z.printSpent(3), 0.0));
    CHECK(near(z.printEstimate(4), 8430.0) && near(z.printSpent(4), 0.0));
    CHECK(z.printRequests().findById(1)->getPlannedDate() == "2026-11-24");
    CHECK(z.printRequests().findById(2)->getPlannedDate() == "2026-10-10");
    CHECK(z.printRequests().findById(3)->getPlannedDate() == "2026-12-05");
    CHECK(z.printRequests().findById(1)->getHistory().size() == 4 && z.printRequests().findById(2)->getHistory().size() == 5);
    CHECK(z.printRequests().findById(4)->getStatus() == PrintStatus::Cancelled);

    // --- правила создания заявки ---
    CHECK(throwsEx<InvalidInputException>([&] {   // электронную книгу печатать нельзя
        z.createPrintRequest(4, 1, 100, BindingType::Perfect, PrintPriority::Normal, 0, "", 1, "2026-12-04"); }));
    CHECK(throwsEx<InvalidInputException>([&] {
        z.createPrintRequest(1, 1, 0, BindingType::Perfect, PrintPriority::Normal, 0, "", 1, "2026-12-04"); }));
    CHECK(throwsEx<ObjectNotFoundException>([&] {
        z.createPrintRequest(1, 99, 10, BindingType::Perfect, PrintPriority::Normal, 0, "", 1, "2026-12-04"); }));
    CHECK(throwsEx<InvalidInputException>([&] {
        z.createPrintRequest(1, 1, 10, BindingType::Perfect, PrintPriority::Normal, -5, "", 1, "2026-12-04"); }));
    PrintRequest& nr = z.createPrintRequest(1, 3, 1000, BindingType::Sewn, PrintPriority::Normal, 0, "Допечатка", 4, "2026-12-04");
    const int nid = nr.getId();
    CHECK(nid == 6 && nr.getStatus() == PrintStatus::New && nr.getPagesPerCopy() == 384 && nr.getEmployeeId() == 4);

    // --- переходы статусов и ход печати ---
    CHECK(throwsEx<PublishingException>([&] { z.changePrintStatus(nid, PrintStatus::Ready, 4, "2026-12-05"); }));
    CHECK(throwsEx<PublishingException>([&] { z.updatePrintProgress(nid, 10, 4, "2026-12-05"); }));   // ещё не согласована
    z.changePrintStatus(nid, PrintStatus::Approved, 4, "2026-12-05", "Макет согласован");
    z.updatePrintProgress(nid, 100000, 4, "2026-12-06");
    CHECK(z.printRequests().findById(nid)->getStatus() == PrintStatus::Printing);                  // печать началась сама
    z.updatePrintProgress(nid, 50000, 4, "2026-12-07");                                             // можно скорректировать вниз
    CHECK(z.printRequests().findById(nid)->getPrintedPages() == 50000);
    CHECK(throwsEx<InvalidInputException>([&] { z.updatePrintProgress(nid, -1, 4, "2026-12-07"); }));
    CHECK(throwsEx<InvalidInputException>([&] { z.updatePrintProgress(nid, 384001, 4, "2026-12-07"); }));  // больше тиража
    CHECK(throwsEx<PublishingException>([&] { z.changePrintStatus(nid, PrintStatus::Binding, 4, "2026-12-07"); }));
    CHECK(throwsEx<PublishingException>([&] { z.updatePrintRequest(nid, 1, 2000, BindingType::Sewn, PrintPriority::Normal, 0, "", 4, "2026-12-08"); }));
    z.updatePrintProgress(nid, 384000, 4, "2026-12-08");
    CHECK(z.printRequests().findById(nid)->getStatus() == PrintStatus::Binding);                   // печать завершена
    z.changePrintStatus(nid, PrintStatus::Ready, 4, "2026-12-09");
    z.changePrintStatus(nid, PrintStatus::Delivered, 4, "2026-12-10", "Выдано в издательство");
    CHECK(z.printRequests().findById(nid)->isFinal() && near(z.printSpent(nid), z.printEstimate(nid)));
    CHECK(throwsEx<PublishingException>([&] { z.changePrintStatus(nid, PrintStatus::Cancelled, 4, "2026-12-11"); }));
    CHECK(throwsEx<PublishingException>([&] { z.removePrintRequest(1); }));                      // в работе
    z.removePrintRequest(nid);
    CHECK(z.printRequests().size() == 5);

    // --- изменение заявки до начала печати ---
    z.updatePrintRequest(3, 3, 3000, BindingType::Hardcover, PrintPriority::Urgent, 100.0, "Увеличили тираж", 1, "2026-12-04");
    CHECK(z.printRequests().findById(3)->getCopies() == 3000 && z.printRequests().findById(3)->getPlannedDate() == "2026-12-03");
    CHECK(near(z.printEstimate(3), (40 + 3000 * (256 * 0.08 + 3.5)) * 1.2 + 100));

    // --- сортировка заявок ---
    z.sortPrintRequests(PrintSortKey::Spent, false);
    CHECK(z.printRequests().getAll()[0]->getId() == 2);
    z.sortPrintRequests(PrintSortKey::Progress, true);
    CHECK(z.printRequests().getAll().back()->getId() == 5);
    z.sortPrintRequests(PrintSortKey::Id, true);

    // --- удаление издания и автора удаляет заявки ---
    z.removePublication(2);
    for (const auto& pr : z.printRequests()) CHECK(pr->getPublicationId() != 2);

    // --- отчёты и уведомления ---
    PublishingHouse w;
    w.loadSampleData();
    const std::string html = w.buildContractHtml(1, "2026-12-04", "Иванова Мария Сергеевна");
    CHECK(html.find("АВТОРСКИЙ ДОГОВОР № 1") != std::string::npos && html.find("Тихий берег") != std::string::npos);
    CHECK(html.find("Иванов Алексей Сергеевич") != std::string::npos && html.find("12,00 %") != std::string::npos);
    CHECK(html.find("sig_author") == std::string::npos);                                         // подписей ещё нет
    const std::string fakePng2 = std::string("\x89PNG\r\n\x1a\n", 8) + "data";
    w.setContractSignatures(1, fakePng2, fakePng2);
    const std::string signedHtml = w.buildContractHtml(1, "2026-12-04", "x");
    CHECK(signedHtml.find("sig_author") != std::string::npos && signedHtml.find("sig_employee") != std::string::npos);
    const std::string order = w.buildPrintOrderHtml(1, "2026-12-04", "x");
    CHECK(order.find("НАРЯД-ЗАКАЗ НА ПЕЧАТЬ № 1") != std::string::npos && order.find("79 770,00 BYN") != std::string::npos);
    CHECK(order.find("460800 из 1152000 стр. (40 %)") != std::string::npos && order.find("Макет утверждён") != std::string::npos);
    const std::string stats = w.buildStatisticsHtml("2026-12-04");
    CHECK(stats.find("Сводка на 04.12.2026") != std::string::npos && stats.find("Типография «Печатный двор»") != std::string::npos);
    const std::string notes = w.buildNotifications("2026-12-04");
    CHECK(notes.find("Заявка на печать №1") != std::string::npos);                               // просрочена
    CHECK(notes.find("№1, №2, №3") != std::string::npos || notes.find("№2, №3") != std::string::npos);
    CHECK(w.buildNotifications("2026-01-01").find("Заявка на печать №1") == std::string::npos);

    // --- сохранение печати и сотрудников ---
    const auto dir3 = std::filesystem::temp_directory_path() / "ph_print_tests";
    FileStorage fs3(dir3.string());
    auto orlova = w.registerEmployee("Орлова", "Анна", "", "Специалист по печати", "orlova", "pass1234");
    w.assignEmployeePosition(orlova->getId(), "Специалист по печати");
    w.saveAll(fs3);
    PublishingHouse back;
    back.loadAll(fs3);
    CHECK(back.printShops().size() == 3 && back.printRequests().size() == 5);
    CHECK(back.printRequests().findById(1)->getHistory().size() == 4 && back.printRequests().findById(1)->getPrintedPages() == 460800);
    CHECK(back.printRequests().findById(2)->getStatus() == PrintStatus::Ready && near(back.printSpent(2), 67478.0));
    CHECK(back.printRequests().findById(4)->getHistory().back().note == "Типография не успевает по срокам");
    CHECK(back.employees().size() == 5 && back.authenticate("orlova", "pass1234")->getFullName() == "Орлова Анна");
    // регистрация сохраняется отдельно и не затрагивает остальные данные
    back.registerEmployee("Белов", "Иван", "", "Редактор", "belov", "pass5678");
    fs3.saveEmployees(back);
    PublishingHouse startup;
    startup.loadSampleData();
    fs3.loadEmployees(startup);
    CHECK(startup.employeeIdByLogin("belov") != 0 && startup.employeeIdByLogin("orlova") != 0);
    CHECK(startup.contracts().size() == 4 && startup.contracts().findById(1)->getEmployeeId() == startup.employeeIdByLogin("ivanova"));
    // повреждённые файлы печати
    { std::ofstream o(dir3 / "print_requests.txt"); o << "1 99 1 0 10 10 0 0 0 0 0 \"2026-01-01\" \"2026-01-10\" \"\"\n"; }
    CHECK(throwsEx<FileCorruptedException>([&] { back.loadAll(fs3); }));                       // издания 99 нет
    { std::ofstream o(dir3 / "print_requests.txt"); o << "garbage\n"; }
    CHECK(throwsEx<FileCorruptedException>([&] { back.loadAll(fs3); }));
    std::filesystem::remove_all(dir3);


    // ================= 64-битные расчёты, отмена действий, изменение изданий =================
    {
        PublishingHouse q;
        q.loadSampleData();
        // тираж 15 000 × 7000 страниц = 105 000 000 страниц (в Windows тип long 32-битный и переполнялся)
        q.addPublication(std::make_shared<PrintBook>(0, "Повелитель тайн", "Роман", 2026, 1, 7000, CoverType::Hard, 15000));
        const int bigPub = static_cast<int>(q.publications().size());
        PrintRequest& big = q.createPrintRequest(bigPub, 2, 15000, BindingType::Hardcover, PrintPriority::Normal, 20000.0, "", 1, "2026-12-05");
        const int bigId = big.getId();
        CHECK(big.totalPages() == 105000000LL);
        q.changePrintStatus(bigId, PrintStatus::Approved, 1, "2026-12-05");
        q.updatePrintProgress(bigId, 52500000, 1, "2026-12-05");
        CHECK(q.printRequests().findById(bigId)->progressPercent() == 50);
        q.updatePrintProgress(bigId, 105000000, 1, "2026-12-05");
        CHECK(q.printRequests().findById(bigId)->progressPercent() == 100);
        CHECK(q.printRequests().findById(bigId)->getStatus() == PrintStatus::Binding);
        // максимум: 1 000 000 экз. × 10 000 страниц = 10 млрд страниц
        q.addPublication(std::make_shared<PrintBook>(0, "Энциклопедия", "История", 2020, 1, 10000, CoverType::Hard, 1000));
        const int hugePub = static_cast<int>(q.publications().size());
        PrintRequest& huge = q.createPrintRequest(hugePub, 1, 1000000, BindingType::Perfect, PrintPriority::Normal, 0, "", 1, "2026-12-05");
        const int hugeId = huge.getId();
        CHECK(huge.totalPages() == 10000000000LL);
        q.changePrintStatus(hugeId, PrintStatus::Approved, 1, "2026-12-05");
        q.updatePrintProgress(hugeId, 5000000000LL, 1, "2026-12-05");
        CHECK(q.printRequests().findById(hugeId)->progressPercent() == 50);
        q.updatePrintProgress(hugeId, 10000000000LL, 1, "2026-12-05");
        CHECK(q.printRequests().findById(hugeId)->progressPercent() == 100);

        // --- отмена последнего действия ---
        PrintRequest& u = q.createPrintRequest(1, 3, 1000, BindingType::Spiral, PrintPriority::Normal, 0, "", 2, "2026-12-05");
        const int uid = u.getId();
        q.changePrintStatus(uid, PrintStatus::Approved, 2, "2026-12-05");
        q.updatePrintProgress(uid, 100000, 2, "2026-12-05");                                  // «печать начата» + 26 %
        auto ur = q.printRequests().findById(uid);
        CHECK(ur->getStatus() == PrintStatus::Printing && ur->getHistory().size() == 3);
        q.updatePrintRequest(uid, 3, 1000, BindingType::Spiral, PrintPriority::Normal, 150.0, "", 2, "2026-12-05");
        CHECK(near(ur->getExtraCosts(), 150.0) && ur->getHistory().size() == 4);
        q.undoPrintAction(uid);                                                               // расходы вернулись
        CHECK(near(ur->getExtraCosts(), 0.0) && ur->getHistory().size() == 3);
        q.updatePrintProgress(uid, 384000, 2, "2026-12-06");                                  // печать завершена
        CHECK(ur->getStatus() == PrintStatus::Binding);
        CHECK(q.undoPrintAction(uid).find("печать завершена") != std::string::npos);
        CHECK(ur->getStatus() == PrintStatus::Printing && ur->getPrintedPages() == 100000);   // вернулись к 26 %
        q.undoPrintAction(uid);                                                               // отмена «печать начата»
        CHECK(ur->getStatus() == PrintStatus::Approved && ur->getPrintedPages() == 0);
        q.undoPrintAction(uid);                                                               // отмена согласования
        CHECK(ur->getStatus() == PrintStatus::New && ur->getHistory().size() == 1);
        CHECK(throwsEx<PublishingException>([&] { q.undoPrintAction(uid); }));                // создание отменить нельзя
        q.changePrintStatus(uid, PrintStatus::Cancelled, 2, "2026-12-07", "передумали");
        q.undoPrintAction(uid);                                                               // отмену заявки тоже можно отменить
        CHECK(ur->getStatus() == PrintStatus::New && !ur->isFinal());

        // --- изменение издания ---
        q.updatePublication(1, std::make_shared<PrintBook>(0, "Тихий берег. Новое издание", "Проза", 2023, 1, 384, CoverType::Soft, 4000));
        CHECK(q.findPublication(1)->getTitle() == "Тихий берег. Новое издание" && q.findPublication(1)->getYear() == 2023);
        CHECK(std::dynamic_pointer_cast<PrintBook>(q.findPublication(1))->getPrintRun() == 4000);
        q.updatePublication(4, std::make_shared<EBook>(0, "Город под дождём", "Детектив", 2025, 2, 4.5, EBookFormat::FB2));
        CHECK(std::dynamic_pointer_cast<EBook>(q.findPublication(4))->getFormat() == EBookFormat::FB2);
        CHECK(throwsEx<InvalidInputException>([&] {   // жанра нет в справочнике
            q.updatePublication(4, std::make_shared<EBook>(0, "Город под дождём", "Нет такого", 2025, 2, 4.5, EBookFormat::FB2)); }));
        // тип издания тоже можно сменить: договор по изданию перенаправляется на новый объект
        const std::string typeNote = q.updatePublication(4, std::make_shared<PrintBook>(0, "Город под дождём", "Детектив", 2025, 2, 100, CoverType::Soft, 800));
        CHECK(q.findPublication(4)->typeName() == "PrintBook" && q.findPublication(4)->getId() == 4);
        CHECK(q.contracts().findById(3)->getPublication() == q.findPublication(4).get());
        CHECK(q.contracts().findById(3)->getPublication()->getTitle() == "Город под дождём");
        // смена автора: договоры по изданию переоформляются на нового автора
        const std::string authorNote = q.updatePublication(1, std::make_shared<PrintBook>(0, "Тихий берег", "Проза", 2023, 3, 384, CoverType::Soft, 4000));
        CHECK(q.findPublication(1)->getAuthorId() == 3 && q.contracts().findById(1)->getAuthor()->getId() == 3);
        CHECK(authorNote.find("переоформлены") != std::string::npos);
        // число страниц: в начатых заявках остаётся прежним, в не начатых обновляется
        q.updatePublication(1, std::make_shared<PrintBook>(0, "Тихий берег", "Проза", 2023, 3, 400, CoverType::Soft, 4000));
        CHECK(q.printRequests().findById(1)->getPagesPerCopy() == 384 && ur->getPagesPerCopy() == 400);
        // после этого договор и дальше редактируется без ошибок согласованности
        q.updateContract(1, 3, 1, 12.0, "2022-02-01", "2030-02-01");
        CHECK(q.contracts().findById(1)->getAuthor()->getId() == 3);
        q.addPublication(std::make_shared<PrintBook>(0, "Новая книга", "Роман", 2026, 1, 100, CoverType::Soft, 500));
        const int freshPub = static_cast<int>(q.publications().size());
        q.updatePublication(freshPub, std::make_shared<PrintBook>(0, "Новая книга", "Роман", 2026, 3, 150, CoverType::Hard, 700));
        CHECK(q.findPublication(freshPub)->getAuthorId() == 3 &&
              std::dynamic_pointer_cast<PrintBook>(q.findPublication(freshPub))->getPageCount() == 150);   // без договоров и заявок можно всё
        CHECK(throwsEx<ObjectNotFoundException>([&] {
            q.updatePublication(99, std::make_shared<PrintBook>(0, "Х", "Роман", 2026, 1, 100, CoverType::Soft, 500)); }));

        // --- отмена после сохранения и загрузки; история старой версии не отменяется ---
        const auto dir4 = std::filesystem::temp_directory_path() / "ph_undo_tests";
        FileStorage fs4(dir4.string());
        PublishingHouse sample;
        sample.loadSampleData();
        sample.saveAll(fs4);
        PublishingHouse loaded;
        loaded.loadAll(fs4);
        const double spentBefore = loaded.printSpent(1);
        loaded.undoPrintAction(1);                                                            // у заявки №1 последнее — «40 %»
        CHECK(loaded.printRequests().findById(1)->getPrintedPages() == 0 && loaded.printSpent(1) < spentBefore);
        {   // файл истории без снимков состояния (старая версия программы)
            std::ofstream o(dir4 / "print_history.txt");
            o << "1 \"2026-11-10\" 0 1 \"Заявка создана\"\n1 \"2026-11-12\" 1 2 \"Согласована\"\n";
        }
        PublishingHouse legacy;
        legacy.loadAll(fs4);
        CHECK(legacy.printRequests().findById(1)->getHistory().size() == 2);
        CHECK(throwsEx<PublishingException>([&] { legacy.undoPrintAction(1); }));
        std::filesystem::remove_all(dir4);
    }


    // ================= полное изменение заявки и каталог =================
    {
        PublishingHouse e;
        e.loadSampleData();
        CHECK(e.printRequests().size() == 5);
        PrintRequestData d;
        d.publicationId = 3; d.shopId = 3; d.copies = 1000; d.binding = BindingType::Hardcover;
        d.priority = PrintPriority::Urgent; d.status = PrintStatus::Printing; d.printedPages = 48000;
        d.extraCosts = 50.0; d.createdDate = "2026-11-25"; d.plannedDate = "2026-12-10"; d.creatorId = 2; d.note = "Правка";
        const std::string description = e.editPrintRequest(3, d, 1, "2026-12-06");
        auto req = e.printRequests().findById(3);
        CHECK(description.find("Изменено вручную") != std::string::npos && description.find("тираж") != std::string::npos);
        CHECK(req->getPublicationId() == 3 && req->getPagesPerCopy() == 96 && req->getCopies() == 1000 && req->getShopId() == 3);
        CHECK(req->getStatus() == PrintStatus::Printing && req->getPrintedPages() == 48000 && req->progressPercent() == 50);
        CHECK(req->getPlannedDate() == "2026-12-10" && req->getEmployeeId() == 2 && req->getNote() == "Правка");
        CHECK(e.editPrintRequest(3, d, 1, "2026-12-06").empty());                 // ничего не изменилось
        e.undoPrintAction(3);                                                     // откат статуса, хода печати и расходов
        CHECK(req->getStatus() == PrintStatus::New && req->getPrintedPages() == 0 && near(req->getExtraCosts(), 0.0));

        PrintRequestData bad = d;
        bad.status = PrintStatus::Delivered; bad.printedPages = 100;              // выдана, но напечатано не всё
        CHECK(throwsEx<InvalidInputException>([&] { e.editPrintRequest(3, bad, 1, "2026-12-06"); }));
        bad = d; bad.status = PrintStatus::Approved; bad.printedPages = 10;
        CHECK(throwsEx<InvalidInputException>([&] { e.editPrintRequest(3, bad, 1, "2026-12-06"); }));
        bad = d; bad.status = PrintStatus::Printing; bad.printedPages = 96000;    // всё напечатано, но статус «Печатается»
        CHECK(throwsEx<InvalidInputException>([&] { e.editPrintRequest(3, bad, 1, "2026-12-06"); }));
        bad = d; bad.printedPages = 96001;
        CHECK(throwsEx<InvalidInputException>([&] { e.editPrintRequest(3, bad, 1, "2026-12-06"); }));
        bad = d; bad.plannedDate = "2026-11-01";                                  // раньше даты создания
        CHECK(throwsEx<InvalidInputException>([&] { e.editPrintRequest(3, bad, 1, "2026-12-06"); }));
        bad = d; bad.createdDate = "25.11.2026";
        CHECK(throwsEx<InvalidInputException>([&] { e.editPrintRequest(3, bad, 1, "2026-12-06"); }));
        bad = d; bad.publicationId = 5;                                           // электронная книга
        CHECK(throwsEx<InvalidInputException>([&] { e.editPrintRequest(3, bad, 1, "2026-12-06"); }));
        bad = d; bad.shopId = 99;
        CHECK(throwsEx<ObjectNotFoundException>([&] { e.editPrintRequest(3, bad, 1, "2026-12-06"); }));
        // завершённую заявку тоже можно править вручную, например вернуть в работу
        PrintRequestData back2 = d;
        back2.publicationId = e.printRequests().findById(5)->getPublicationId(); back2.shopId = 2; back2.copies = 2000;
        back2.binding = BindingType::Perfect; back2.status = PrintStatus::Printing; back2.printedPages = 100000;
        back2.createdDate = "2026-08-01"; back2.plannedDate = "2026-08-20"; back2.creatorId = 1; back2.note = "Первый тираж";
        e.editPrintRequest(5, back2, 1, "2026-12-06");
        CHECK(e.printRequests().findById(5)->getStatus() == PrintStatus::Printing && e.stockInfo(2).received == 0);   // на склад уже не принят

        // --- каталог ---
        PublishingHouse c;
        c.loadSampleData();
        CHECK((c.catalogPublicationIds() == std::vector<int>{2, 3}));
        const StockInfo s2 = c.stockInfo(2);
        CHECK(s2.printed == 2000 && s2.received == 2000 && s2.inTransit == 0 && s2.reserved == 305 && s2.shipped == 150 &&
              s2.available() == 1545);
        const StockInfo s3 = c.stockInfo(3);
        CHECK(s3.printed == 5000 && s3.inTransit == 5000 && s3.received == 0 && s3.available() == 0);
        CHECK(near(c.catalogItem(2).getPrice(), 14.5) && c.catalogItem(2).getMinStock() == 100);
        CHECK(near(c.catalogItem(1).getPrice(), 20.0) && c.catalogItem(1).getMinStock() == 50 && !c.catalogItem(1).hasCover());
        CHECK(c.inCatalog(2) && !c.inCatalog(1) && !c.inCatalog(5));

        CHECK(throwsEx<PublishingException>([&] { c.createOrder(3, "Магазин «Книги»", 10, 1, "2026-12-06"); }));   // на складе 0
        CHECK(throwsEx<PublishingException>([&] { c.createOrder(1, "Магазин «Книги»", 10, 1, "2026-12-06"); }));   // не напечатано
        CHECK(throwsEx<PublishingException>([&] { c.createOrder(2, "Магазин «Книги»", 1546, 1, "2026-12-06"); }));
        CHECK(throwsEx<InvalidInputException>([&] { c.createOrder(2, "Х", 5, 1, "2026-12-06"); }));
        CHECK(throwsEx<InvalidInputException>([&] { c.createOrder(2, "Магазин «Книги»", 0, 1, "2026-12-06"); }));
        CatalogOrder& all = c.createOrder(2, "Магазин «Книги»", 1545, 1, "2026-12-06");
        const int allId = all.getId();
        CHECK(c.stockInfo(2).available() == 0 && near(all.getUnitPrice(), 14.5) && near(all.total(), 1545 * 14.5));
        CHECK(throwsEx<PublishingException>([&] { c.createOrder(2, "Ещё один покупатель", 1, 1, "2026-12-06"); }));
        c.changeOrderStatus(allId, OrderStatus::Cancelled);                       // при отмене экземпляры возвращаются
        CHECK(c.stockInfo(2).available() == 1545);
        CHECK(throwsEx<PublishingException>([&] { c.changeOrderStatus(allId, OrderStatus::Paid); }));
        CHECK(throwsEx<PublishingException>([&] { c.changeOrderStatus(2, OrderStatus::Paid); }));     // выдан — дальше нельзя
        CHECK(throwsEx<PublishingException>([&] { c.changeOrderStatus(3, OrderStatus::Shipped); }));  // «Новый» сразу в «Выдан» нельзя
        c.changeOrderStatus(3, OrderStatus::Paid);
        c.changeOrderStatus(3, OrderStatus::Shipped);
        CHECK(c.stockInfo(2).shipped == 155 && c.stockInfo(2).reserved == 300);
        c.updateCatalogItem(2, 16.0, 2000, "Новое описание");                      // цена в старых заказах не меняется
        CHECK(near(c.catalogOrders().findById(1)->getUnitPrice(), 14.5) && near(c.catalogItem(2).getPrice(), 16.0));
        CHECK(throwsEx<InvalidInputException>([&] { c.updateCatalogItem(2, 0.0, 10, ""); }));
        CHECK(throwsEx<InvalidInputException>([&] { c.updateCatalogItem(2, 10.0, -1, ""); }));
        CHECK(c.ordersOf(2).size() == 4 && c.ordersOf(3).empty());
        c.removeOrder(allId);
        CHECK(c.ordersOf(2).size() == 3 && throwsEx<ObjectNotFoundException>([&] { c.removeOrder(allId); }));
        // порог 2000 выше остатка — каталог предупреждает
        CHECK(c.buildNotifications("2026-12-06").find("Заканчиваются экземпляры") != std::string::npos);
        CHECK(c.buildStatisticsHtml("2026-12-06").find("Каталог и заказы") != std::string::npos);

        // --- обложка и сохранение ---
        const std::string png = std::string("\x89PNG\r\n\x1a\n", 8) + "cover-bytes";
        c.setCatalogCover(2, png);
        CHECK(c.catalogItem(2).hasCover() && c.catalogItem(2).getCover() == png);
        CHECK(throwsEx<InvalidInputException>([&] { c.setCatalogCover(2, "не картинка"); }));
        CHECK(c.catalogItem(2).getCover() == png);
        const auto dir5 = std::filesystem::temp_directory_path() / u8"ph_каталог_тест";
        const std::string dir5s(reinterpret_cast<const char*>(dir5.u8string().c_str()));
        FileStorage fs5(dir5s);
        c.saveAll(fs5);
        PublishingHouse c2;
        c2.loadAll(fs5);
        CHECK(c2.catalogItem(2).getCover() == png && c2.catalogItem(2).getAnnotation() == "Новое описание");
        CHECK(near(c2.catalogItem(2).getPrice(), 16.0) && c2.catalogItem(2).getMinStock() == 2000);
        CHECK(c2.catalogOrders().size() == 3 && c2.catalogOrders().findById(1)->getCustomer() == "Книжный магазин «Лабиринт»");
        CHECK(c2.stockInfo(2).available() == c.stockInfo(2).available() && c2.stockInfo(2).shipped == 155);
        c.setCatalogCover(2, "");                                                  // обложку можно убрать
        c.saveAll(fs5);
        c2.loadAll(fs5);
        CHECK(!c2.catalogItem(2).hasCover());
        // удаление издания убирает его карточку и заказы
        c2.removePublication(2);
        CHECK(c2.ordersOf(2).empty() && throwsEx<ObjectNotFoundException>([&] { c2.catalogItems().findById(2); }));
        std::filesystem::remove_all(dir5);
    }

    std::cout << "Проверок выполнено: " << total << ", успешно: " << passed << "\n";
    return passed == total ? 0 : 1;
}
