#include <utility>
#include <memory>
#include "gui/headers/MainWindow.h"
#include "gui/headers/QtOwnership.h"
#include <QAction>
#include <QCloseEvent>
#include <QBuffer>
#include <QBoxLayout>
#include <QComboBox>
#include <QCoreApplication>
#include <QDate>
#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QImage>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QPair>
#include <QSet>
#include <QVariantMap>
#include <QList>
#include <QSettings>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStringList>
#include <QTabWidget>
#include <QTabBar>
#include <QTableView>
#include <QTextBrowser>
#include <QTableWidget>
#include "core/headers/EnumUtils.h"
#include "core/headers/Logger.h"
#include <QTableWidgetItem>
#include <QAbstractItemView>
#include <QTimer>
#include <QToolButton>
#include <QFileInfo>
#include <QDir>
#include <QUuid>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>
#include <array>
#include <ranges>
#include <format>
#include <initializer_list>
#include <string>
#include <vector>
#include "gui/headers/AuthorDialog.h"
#include "gui/headers/SubmissionDialog.h"
#include "gui/headers/CatalogItemDialog.h"
#include "gui/headers/CatalogOrderDialog.h"
#include "gui/headers/CatalogOrderTableModel.h"
#include "gui/headers/CoverRenderer.h"
#include "gui/headers/AuthorTableModel.h"
#include "gui/headers/ButtonDelegate.h"
#include "gui/headers/ContractDialog.h"
#include "gui/headers/ContractTableModel.h"
#include "gui/headers/GenreDialog.h"
#include "gui/headers/GenreTableModel.h"
#include "gui/headers/InputRules.h"
#include "gui/headers/LoginDialog.h"
#include "gui/headers/PdfExporter.h"
#include "gui/headers/PrintRequestDialog.h"
#include "gui/headers/PrintRequestTableModel.h"
#include "gui/headers/PrintShopDialog.h"
#include "gui/headers/PrintShopTableModel.h"
#include "gui/headers/PrintTrackingDialog.h"
#include "gui/headers/ProgressDelegate.h"
#include "gui/headers/PublicationDialog.h"
#include "gui/headers/PublicationTableModel.h"
#include "gui/headers/SignatureDialog.h"
#include "core/headers/PrintBook.h"
#include "core/headers/Utils.h"

namespace {
const std::array<ContractStatus, 5> kStatuses{{ContractStatus::Draft, ContractStatus::Signed,
                                    ContractStatus::Active, ContractStatus::Expired,
                                    ContractStatus::Terminated}};

bool matchesCatalogFilter(std::string_view searchNeedle, int filter,
                          const PublicationPtr& publication, const StockInfo& stock,
                          const CatalogItem& catalogItem) {
    if (!searchNeedle.empty() && !util::contains(util::toLowerUtf8(publication->getTitle()), searchNeedle)) {
        return false;
    }
    const bool lowStock = stock.received > 0 && stock.available() < catalogItem.getMinStock();
    switch (filter) {
        case 1: return stock.available() > 0;
        case 2: return lowStock;
        case 3: return stock.available() <= 0;
        case 4: return stock.inTransit > 0;
        default: return true;
    }
}

QString storePublicationDocx(const QString& sourcePath) {
    if (sourcePath.isEmpty()) return {};
    const QString directory = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                  .filePath("publication_texts");
    if (!QDir().mkpath(directory)) return {};
    const QString storedPath = QDir(directory).filePath(
        QUuid::createUuid().toString(QUuid::WithoutBraces) + ".docx");
    return QFile::copy(sourcePath, storedPath) ? storedPath : QString{};
}

QString catalogStockSummary(const StockInfo& stock, const CatalogItem& item) {
    if (stock.received == 0 && stock.inTransit > 0) {
        return QString("Ожидает выдачи: %1 экз.").arg(stock.inTransit);
    }
    if (stock.available() <= 0) {
        return "Нет в наличии";
    }
    const bool lowStock = stock.available() < item.getMinStock();
    const QString suffix = lowStock ? " (мало)" : "";
    return QString("В наличии: %1 экз.").arg(stock.available()) + suffix;
}

struct SortItem {
    const char* title;
    int key;
};

                                                                    
void fillSortBoxes(QComboBox* keyBox, QComboBox* orderBox, std::initializer_list<SortItem> items) {
    for (const SortItem& it : items) keyBox->addItem(QString::fromUtf8(it.title), it.key);
    orderBox->addItem("По возрастанию");
    orderBox->addItem("По убыванию");
}

                                                                        
template <typename LayoutType>
LayoutType* makeWidgetLayout(QWidget* parent) {
    auto layout = std::make_unique<LayoutType>(parent);
    return layout.release();
}

QPushButton* makeAddButton(const QString& text, QWidget* parent) {
    auto* button = makeQtOwned<QPushButton>(parent, text);
    button->setMinimumHeight(36);
    button->setProperty("primary", true);
    return button;
}

                                                                  
                                                                      
                                                          
template <typename LayoutType>
LayoutType* makeNestedLayout(QBoxLayout* parentLayout) {
    auto layout = std::make_unique<LayoutType>();
    LayoutType* result = layout.get();
    parentLayout->addLayout(result);
    layout.release();
    return result;
}


QList<QVariantMap> readSubmissionRows(QSettings& settings) {
    const int count = settings.beginReadArray("editorialSubmissions");
    QList<QVariantMap> rows;
    rows.reserve(count);
    for (int index = 0; index < count; ++index) {
        settings.setArrayIndex(index);
        QVariantMap row;
        for (const QString& key : settings.childKeys()) {
            row.insert(key, settings.value(key));
        }
        rows.append(row);
    }
    settings.endArray();
    return rows;
}

void writeSubmissionRows(QSettings& settings, const QList<QVariantMap>& rows) {
    settings.remove("editorialSubmissions");
    settings.beginWriteArray("editorialSubmissions");
    for (int index = 0; index < rows.size(); ++index) {
        settings.setArrayIndex(index);
        for (auto it = rows[index].cbegin(); it != rows[index].cend(); ++it) {
            settings.setValue(it.key(), it.value());
        }
    }
    settings.endArray();
}

QString ensureSampleTextsAvailable() {
    const QString appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString sampleDir = QDir(appDataDir).filePath("sample_texts");
    if (!QDir().mkpath(sampleDir)) return {};

    for (int i = 1; i <= 5; ++i) {
        const QString fileName = QString("sample_%1.docx").arg(i);
        const QString destination = QDir(sampleDir).filePath(fileName);
        if (QFileInfo::exists(destination)) continue;

        QFile resource(QString(":/sample_texts/") + fileName);
        if (!resource.exists() || !resource.open(QIODevice::ReadOnly)) continue;

        QFile output(destination);
        if (output.open(QIODevice::WriteOnly)) {
            output.write(resource.readAll());
            output.close();
        }
    }
    return sampleDir;
}
}

class MainWindowCatalog {
public:
    static int selectedCatalogId(const MainWindow& window);
    static void refreshCatalog(MainWindow& window);
    static void showCatalogDetails(MainWindow& window, int publicationId);
    static void setCatalogCover(MainWindow& window);
    static void clearCatalogCover(MainWindow& window);
    static void editCatalogItem(MainWindow& window);
    static void createCatalogOrder(MainWindow& window);
    static void reorderPrint(MainWindow& window);
    static void changeCatalogOrderStatus(MainWindow& window);
    static void deleteCatalogOrder(MainWindow& window, int orderId);
};


class MainWindowEditorial {
public:
    static void submitWork(MainWindow& window);
    static void refreshSubmissionTable(MainWindow& window);
    static void showSubmissionContextMenu(MainWindow& window, const QPoint& position);
    static void openSelectedSubmission(MainWindow& window);
    static void changeSubmissionStatus(MainWindow& window, bool approved);
    static void deleteRejectedSubmissions(MainWindow& window);
};

class MainWindowActions {
public:
    static void addAuthor(MainWindow& window);
    static void editAuthor(MainWindow& window, int id);
    static void deleteAuthor(MainWindow& window, int id);
    static void addPublication(MainWindow& window);
    static void editPublication(MainWindow& window, int id);
    static void deletePublication(MainWindow& window, int id);
    static void signContract(MainWindow& window);
    static void editContract(MainWindow& window, int id);
    static void deleteContract(MainWindow& window, int id);
    static void changeContractStatus(MainWindow& window);
    static void calculateRoyalty(MainWindow& window);
    static void saveReport(MainWindow& window);
    static void saveContractPdf(MainWindow& window);
    static void openSignatures(MainWindow& window);
    static void addGenre(MainWindow& window);
    static void editGenre(MainWindow& window, int id);
    static void deleteGenre(MainWindow& window, int id);
    static void addShop(MainWindow& window);
    static void editShop(MainWindow& window, int id);
    static void deleteShop(MainWindow& window, int id);
    static void addPrintRequest(MainWindow& window, int preselectPublication = 0);
    static void editPrintRequest(MainWindow& window, int id);
    static void deletePrintRequest(MainWindow& window, int id);
    static void openTracking(MainWindow& window, int id);
    static void savePrintOrderPdf(MainWindow& window, int id);
};

class MainWindowDataController {
public:
    static bool save(MainWindow& window);
    static void load(MainWindow& window);
    static void loadSamples(MainWindow& window);
};

class MainWindowUiBuilder {
public:
    static QTableView* createView(MainWindow& window, QAbstractItemModel* model, int stretchColumn);
    static void addRowButton(const MainWindow& window, QTableView* view, int column, const QString& text,
                             const std::function<void(int)>& action);
    static void buildUi(MainWindow& window);
    static void buildAuthorTab(MainWindow& window);
    static void buildPublicationTab(MainWindow& window);
    static void buildContractTab(MainWindow& window);
    static void buildMyContractTab(MainWindow& window);
    static void buildPrintTab(MainWindow& window);
    static void buildCatalogTab(MainWindow& window);
    static void buildShopTab(MainWindow& window);
    static void buildGenreTab(MainWindow& window);
    static void buildStatisticsTab(MainWindow& window);
    static void buildStaffTab(MainWindow& window);
    static void buildProposalTab(MainWindow& window);
    static void buildReviewTab(MainWindow& window);
    static QWidget* buildNavigation(MainWindow& window);
    static void installContextMenu(MainWindow& window, QTableView* view,
                                   const std::function<void(int)>& edit,
                                   const std::function<void(int)>& remove);
    static void openPublicationText(MainWindow& window, const QModelIndex& index);
    static void openPublicationTextById(MainWindow& window, int id);
    static QString currentRoleName(const MainWindow& window);
    static bool canEditRows(const MainWindow& window, const QTableView* view, const QString& role);
    static void showTableContextMenu(MainWindow& window, QTableView* view, const QPoint& position,
                                     const std::function<void(int)>& edit,
                                     const std::function<void(int)>& remove);
    static void assignSelectedEmployeeRole(MainWindow& window);
    static void activateNavigationGroup(MainWindow& window, const QPushButton* button);
    static QPushButton* makeNavigationButton(MainWindow& window, const QString& title, const QStringList& names);
    static void showPublicationContextMenu(MainWindow& window, const QPoint& position);
    static void buildContextMenus(MainWindow& window);
    static void buildCentralWidget(MainWindow& window, QWidget* navigation);
};

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      storage_(std::make_unique<FileStorage>(
          (QCoreApplication::applicationDirPath() + "/data").toStdString())) {
    models_.author = makeQtOwned<AuthorTableModel>(this, house_->authors());
    models_.publication = makeQtOwned<PublicationTableModel>(this, house_->publications(), house_->authors());
    models_.contracts = makeQtOwned<ContractTableModel>(this, house_->contracts(), house_->employees(),
                                                        ContractTableModel::Mode::All);
    models_.myContracts = makeQtOwned<ContractTableModel>(this, house_->contracts(), house_->employees(),
                                                            ContractTableModel::Mode::Mine);
    models_.genres = makeQtOwned<GenreTableModel>(this, house_->genres(), house_->publications());
    models_.shops = makeQtOwned<PrintShopTableModel>(this, house_->printShops(), house_->printRequests());
    models_.printRequests = makeQtOwned<PrintRequestTableModel>(this, *house_);
    models_.catalogOrders = makeQtOwned<CatalogOrderTableModel>(this, *house_);

    MainWindowUiBuilder::buildUi(*this);
    restoreUiState();

                                                                                             
    if (storage_->hasData()) {
        try {
            house_->loadAll(*storage_);
        } catch (const PublishingException& e) {
            QMessageBox::warning(
                this, "Ошибка загрузки",
                QString::fromStdString(e.what()) +
                    "\n\nБудут показаны примеры данных. Файлы не изменены: если сохранить данные, "
                    "программа заменит повреждённые файлы.");
            house_->loadSampleData();
            loadFailed_ = true;
        }
    } else {
        house_->loadSampleData();
        try {
            storage_->loadEmployees(*house_);                                                          
        } catch (const PublishingException& error) {
            statusBar()->showMessage(
                QString("Не удалось загрузить дополнительные данные сотрудников: %1")
                    .arg(QString::fromUtf8(error.what())),
                10000);
        }
    }
                                                                                                    
    const QString sampleDir = ensureSampleTextsAvailable();
    QSettings textSettings;
    const auto publications = house_->publications().getAll();
    for (int i = 0; i < static_cast<int>(publications.size()); ++i) {
        const int publicationId = publications[static_cast<size_t>(i)]->getId();
        const QString key = QString("publicationText/%1").arg(publicationId);
        const QString existing = textSettings.value(key).toString();
        if (existing.isEmpty() || !QFileInfo::exists(existing)) {
            const QString samplePath = QDir(sampleDir).filePath(
                QString("sample_%1.docx").arg((i % 5) + 1));
            if (!sampleDir.isEmpty() && QFileInfo::exists(samplePath))
                textSettings.setValue(key, samplePath);
        }
    }
    refreshAll();
}

MainWindow::~MainWindow() = default;

                                                            



                                                                        

























































namespace {
struct UserRolePermissions {
    QString role;
    bool admin = false;
    bool editor = false;
    bool designer = false;
    bool manager = false;
    bool printStaff = false;
    bool guest = true;
    bool staff = false;
    bool catalogEditor = false;
};
}

class MainWindowPermissions {
public:
    static void apply(MainWindow& window) {
        const UserRolePermissions permissions = determineRole(window);
        resetEditingControls(window, permissions);
        hideTableActionColumns(window);
        setTabPermissions(window, permissions);
        setActionPermissions(window, permissions);
        updateNavigation(window);
        refreshStaffTable(window);
        updateUserControls(window, permissions);
    }

private:
    static UserRolePermissions determineRole(const MainWindow& window) {
        UserRolePermissions result;
        result.role = window.employee_
            ? QString::fromStdString(window.employee_->getPosition())
            : QString("Гость");
        result.admin = result.role == "Главный администратор";
        result.editor = result.role == "Редактор";
        result.designer = result.role == "Дизайнер";
        result.manager = result.role == "Менеджер по договорам";
        result.printStaff = result.role == "Специалист по печати";
        result.guest = result.role == "Гость";
        result.staff = !result.guest && !result.role.isEmpty();
        result.catalogEditor = result.admin || result.designer;
        return result;
    }

    static void resetEditingControls(MainWindow& window, const UserRolePermissions& permissions) {
        for (QWidget* widget : window.actionUi_.editOnly) {
            widget->setVisible(false);
        }
        window.actionUi_.save->setVisible(permissions.staff);
        window.actionUi_.save->setEnabled(permissions.staff);
        window.actionUi_.samples->setVisible(permissions.admin);
        window.actionUi_.samples->setEnabled(permissions.admin);

        for (QWidget* widget : window.findChildren<QWidget*>()) {
            if (widget->objectName() == "catalogEditControl") {
                widget->setVisible(permissions.catalogEditor);
            }
        }
    }

    static void hideTableActionColumns(MainWindow& window) {
        window.tableUi_.authors->setColumnHidden(AuthorTableModel::ColDelete, true);
        window.tableUi_.authors->setColumnHidden(AuthorTableModel::ColEdit, true);
        window.tableUi_.publications->setColumnHidden(PublicationTableModel::ColDelete, true);
        window.tableUi_.publications->setColumnHidden(PublicationTableModel::ColEdit, true);
        window.tableUi_.contracts->setColumnHidden(
            window.models_.contracts->columnOf(ContractTableModel::ColDelete), true);
        window.tableUi_.contracts->setColumnHidden(
            window.models_.contracts->columnOf(ContractTableModel::ColEdit), true);
        window.tableUi_.genres->setColumnHidden(GenreTableModel::ColDelete, true);
        window.tableUi_.genres->setColumnHidden(GenreTableModel::ColEdit, true);
        window.tableUi_.shops->setColumnHidden(PrintShopTableModel::ColDelete, true);
        window.tableUi_.shops->setColumnHidden(PrintShopTableModel::ColEdit, true);
        window.tableUi_.printRequests->setColumnHidden(PrintRequestTableModel::ColDelete, true);
        window.tableUi_.printRequests->setColumnHidden(PrintRequestTableModel::ColEdit, true);
        window.catalogUi_.orders->setColumnHidden(CatalogOrderTableModel::ColDelete, true);
    }

    static void setTabPermissions(MainWindow& window, const UserRolePermissions& permissions) {
        const std::array<std::pair<const char*, bool>, 12> tabRules{{
            {"Администрирование", permissions.admin},
            {"Редакторская очередь", permissions.admin || permissions.editor},
            {"Авторы", permissions.admin || permissions.editor || permissions.designer || permissions.manager},
            {"Издания", permissions.admin || permissions.editor || permissions.designer || permissions.manager},
            {"Договоры", permissions.admin || permissions.designer || permissions.manager || permissions.printStaff},
            {"Мои договоры", permissions.admin || permissions.manager},
            {"Заявки на печать", permissions.admin || permissions.printStaff},
            {"Типографии", permissions.admin || permissions.printStaff},
            {"Каталог", true},
            {"Жанры", permissions.admin},
            {"Статистика", !permissions.guest},
            {"Предложить текст", permissions.guest || permissions.admin}
        }};

        for (const auto& [tabName, visible] : tabRules) {
            for (int index = 0; index < window.tabUi_.tabs->count(); ++index) {
                if (window.tabUi_.tabs->tabText(index) == QString::fromUtf8(tabName)) {
                    window.tabUi_.tabs->setTabVisible(index, visible);
                }
            }
        }
    }

    static void setActionPermissions(const MainWindow& window, const UserRolePermissions& permissions) {
        const std::array<std::pair<const char*, bool>, 18> controlRules{{
            {"addAuthorBtn", permissions.admin},
            {"addPubBtn", permissions.admin},
            {"signBtn", permissions.admin || permissions.manager},
            {"statusBtn", permissions.admin},
            {"addPrintBtn", permissions.admin || permissions.printStaff},
            {"addShopBtn", permissions.admin || permissions.printStaff},
            {"addGenreBtn", permissions.admin},
            {"deleteRejectedBtn", permissions.admin},
            {"coverBtn", permissions.catalogEditor},
            {"clearCoverBtn", permissions.catalogEditor},
            {"dataBtn", permissions.catalogEditor},
            {"orderBtn", permissions.catalogEditor || permissions.guest},
            {"reorderBtn", permissions.catalogEditor},
            {"orderStatusBtn", permissions.catalogEditor},
            {"contractSignaturesBtn", permissions.admin || permissions.manager},
            {"contractPdfBtn", permissions.admin || permissions.manager || permissions.printStaff},
            {"contractCsvBtn", permissions.admin},
            {"myContractSignaturesBtn", permissions.admin || permissions.manager}
        }};
        for (const auto& [objectName, visible] : controlRules) {
            if (QWidget* widget = window.findChild<QWidget*>(QString::fromUtf8(objectName))) {
                widget->setVisible(visible);
            }
        }
        if (QWidget* widget = window.findChild<QWidget*>("myContractPdfBtn")) {
            widget->setVisible(permissions.admin || permissions.manager);
        }

        for (QPushButton* button : window.findChildren<QPushButton*>("uploadPublicationText")) {
            button->setVisible(permissions.admin || permissions.editor);
            button->setEnabled(permissions.admin || permissions.editor);
        }
    }

    static void updateNavigation(const MainWindow& window) {
        for (int index = 0; index < window.tabUi_.tabs->count(); ++index) {
            window.tabUi_.tabs->widget(index)->setProperty(
                "roleAllowed", window.tabUi_.tabs->isTabVisible(index));
        }

        QStringList activeNames;
        for (QPushButton* button : window.findChildren<QPushButton*>("navigationButton")) {
            const QStringList names = button->property("tabNames").toStringList();
            bool anyAllowed = false;
            for (int index = 0; index < window.tabUi_.tabs->count(); ++index) {
                const QString tabName = window.tabUi_.tabs->tabText(index);
                const bool allowed = window.tabUi_.tabs->widget(index)->property("roleAllowed").toBool();
                if (names.contains(tabName) && allowed) {
                    anyAllowed = true;
                }
            }
            button->setVisible(anyAllowed);
            if (button->property("activeGroup").toBool()) {
                activeNames = names;
            }
        }

        if (activeNames.isEmpty()) {
            activeNames = {"Авторы", "Издания", "Жанры", "Предложить текст"};
        }
        for (int index = 0; index < window.tabUi_.tabs->count(); ++index) {
            const bool allowed = window.tabUi_.tabs->widget(index)->property("roleAllowed").toBool();
            window.tabUi_.tabs->setTabVisible(index, allowed && activeNames.contains(window.tabUi_.tabs->tabText(index)));
        }

        const int currentIndex = window.tabUi_.tabs->currentIndex();
        if (currentIndex < 0 || !window.tabUi_.tabs->isTabVisible(currentIndex)) {
            for (int index = 0; index < window.tabUi_.tabs->count(); ++index) {
                if (window.tabUi_.tabs->isTabVisible(index)) {
                    window.tabUi_.tabs->setCurrentIndex(index);
                    break;
                }
            }
        }
    }

    static void refreshStaffTable(MainWindow& window) {
        if (!window.tableUi_.staff) {
            return;
        }
        window.tableUi_.staff->setRowCount(static_cast<int>(window.house_->employees().size()));
        int row = 0;
        for (const auto& employee : window.house_->employees()) {
            const std::array<QString, 3> values{{
                QString::fromStdString(employee->getFullName()),
                QString::fromStdString(employee->getLogin()),
                QString::fromStdString(employee->getPosition())
            }};
            for (int column = 0; column < static_cast<int>(values.size()); ++column) {
                auto item = std::make_unique<QTableWidgetItem>(values[static_cast<std::size_t>(column)]);
                if (column == 0) {
                    item->setData(Qt::UserRole, employee->getId());
                }
                window.tableUi_.staff->setItem(row, column, item.get());
                item.release();
            }
            ++row;
        }
    }

    static void updateUserControls(MainWindow& window, const UserRolePermissions& permissions) {
        MainWindowEditorial::refreshSubmissionTable(window);
        const QString displayName = window.employee_
            ? QString::fromStdString(window.employee_->getFullName())
            : QString("Гость");
        if (permissions.staff) {
            window.userUi_.user->setText(QString("Сотрудник: %1 (%2)").arg(displayName, permissions.role));
        } else {
            window.userUi_.user->setText(QString("Пользователь: %1 (Гость)").arg(displayName));
        }
        window.updateTitle();
    }
};

void MainWindow::applyPermissions() {
    MainWindowPermissions::apply(*this);
}

void MainWindow::updateTitle() {
    QString title = "Книжное издательство";
    title += employee_ ? " — " + QString::fromStdString(employee_->getLogin()) : QString(" — пользователь");
    if (dirty_) title += " *";
    setWindowTitle(title);
}

void MainWindow::updateMyInfo() {
    if (!employee_) {
        userUi_.myInformation->clear();
        return;
    }
    const auto contracts = house_->contractsOfEmployee(employee_->getId());
    std::vector<std::string> partners;                                                        
    for (const auto& c : contracts) {
        const std::string name = c->getAuthor()->getFullName();
        if (!util::containsValue(partners, name)) partners.push_back(name);
    }
    QString text = QString("<b>%1</b> — %2<br>Заключено договоров: <b>%3</b>")
                       .arg(QString::fromStdString(employee_->getFullName()).toHtmlEscaped(),
                            QString::fromStdString(employee_->getPosition()).toHtmlEscaped())
                       .arg(static_cast<int>(contracts.size()));
    if (partners.empty()) {
        text += "<br>Вы ещё не заключали договоров. Новые договоры появятся здесь автоматически.";
    } else {
        QStringList names;
        for (const auto& n : partners) names << QString::fromStdString(n).toHtmlEscaped();
        text += "<br>С кем заключены договоры (авторы): " + names.join(", ");
    }
    userUi_.myInformation->setText(text);
}

void MainWindow::refreshStats() {
    tableUi_.statistics->setHtml(QString::fromStdString(house_->buildStatisticsHtml(util::todayIso())));
}

                                                                   

bool MainWindow::login() {
    QSettings settings;
    LoginDialog dialog(*house_, [this] { storage_->saveEmployees(*house_); },
                       settings.value("lastLogin").toString(), isVisible() ? this : nullptr);
    if (dialog.exec() != QDialog::Accepted) return false;

    employee_ = dialog.employee();
    if (employee_) settings.setValue("lastLogin", QString::fromStdString(employee_->getLogin()));
    applyPermissions();
    refreshAll();

    if (const int tab = settings.value("tab", 0).toInt();                                    
        tab >= 0 && tab < tabUi_.tabs->count() && tabUi_.tabs->isTabVisible(tab))
        tabUi_.tabs->setCurrentIndex(tab);
    statusBar()->showMessage(employee_ && employee_->getPosition() == "Гость" ? "Вы вошли как обычный пользователь" : "Вы вошли в систему");
    return true;
}

void MainWindow::switchUser() {
    if (!maybeSave()) return;
    login();
}

void MainWindow::showNotifications() {
    const QString text = QString::fromStdString(house_->buildNotifications(util::todayIso()));
    if (text.isEmpty()) return;
    QMessageBox box(QMessageBox::Warning, "Требует внимания",
                    "Есть вопросы, которые требуют внимания:\n\n" + text, QMessageBox::Ok, this);
    box.exec();
}

void MainWindow::markDirty() {
    dirty_ = true;
    updateTitle();
}

bool MainWindow::saveData() {
    return MainWindowDataController::save(*this);
}

bool MainWindowDataController::save(MainWindow& window) {
    try {
        window.house_->saveAll(*window.storage_);
    } catch (const PublishingException& error) {
        window.showError(error);
        return false;
    }
    window.dirty_ = false;
    window.loadFailed_ = false;
    window.saveUiState();
    window.updateTitle();
    window.statusBar()->showMessage("Всё сохранено в " + QString::fromStdString(window.storage_->dataDir()));
    return true;
}

                                                                                    
bool MainWindow::maybeSave() {
    if (!dirty_) return true;
    QString text = "В данных есть несохранённые изменения. Сохранить их?";
    if (loadFailed_)
        text += "\n\nВнимание: файлы данных при запуске были повреждены, сохранение заменит их.";
    QMessageBox box(QMessageBox::Question, "Несохранённые изменения", text, QMessageBox::NoButton, this);
    QPushButton* saveButton = box.addButton("Сохранить", QMessageBox::AcceptRole);
    box.addButton("Не сохранять", QMessageBox::DestructiveRole);
    const QPushButton* cancelButton = box.addButton("Отмена", QMessageBox::RejectRole);
    box.setDefaultButton(saveButton);
    box.exec();
    if (box.clickedButton() == saveButton) return saveData();
    return box.clickedButton() != cancelButton;                                                              
}

                                                                              
void MainWindow::saveUiState() const {
    QSettings settings;
    settings.setValue("geometry", saveGeometry());
    settings.setValue("tab", tabUi_.tabs->currentIndex());
    settings.setValue("pubSort", searchUi_.publicationSort->currentIndex());
    settings.setValue("pubOrder", searchUi_.publicationOrder->currentIndex());
    settings.setValue("contractSort", searchUi_.contractSort->currentIndex());
    settings.setValue("contractOrder", searchUi_.contractOrder->currentIndex());
    settings.setValue("printSort", searchUi_.printSort->currentIndex());
    settings.setValue("printOrder", searchUi_.printOrder->currentIndex());
    settings.setValue("printStatus", searchUi_.printStatus->currentIndex());
}

void MainWindow::restoreUiState() {
    QSettings settings;
    restoreGeometry(settings.value("geometry").toByteArray());
    auto restoreBox = [&settings](QComboBox* box, const char* key) {
        const int index = settings.value(key, 0).toInt();
        if (index >= 0 && index < box->count()) {
            const bool wasBlocked = box->blockSignals(true);
            box->setCurrentIndex(index);
            box->blockSignals(wasBlocked);
        }
    };
    restoreBox(searchUi_.publicationSort, "pubSort");
    restoreBox(searchUi_.publicationOrder, "pubOrder");
    restoreBox(searchUi_.contractSort, "contractSort");
    restoreBox(searchUi_.contractOrder, "contractOrder");
    restoreBox(searchUi_.printSort, "printSort");
    restoreBox(searchUi_.printOrder, "printOrder");
    restoreBox(searchUi_.printStatus, "printStatus");
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (!maybeSave()) {
        event->ignore();
        return;
    }
    saveUiState();
    event->accept();
}

                                                                    

int MainWindow::selectedId(const QTableView* view) {
    const QModelIndex idx = view->currentIndex();
    if (!idx.isValid()) return -1;
    return view->model()->data(view->model()->index(idx.row(), 0), Qt::UserRole).toInt();
}

int MainWindow::currentContractId() const {
    return selectedId(tabUi_.tabs->currentWidget() == tabUi_.myTab ? tableUi_.myContracts : tableUi_.contracts);
}

void MainWindow::showError(const PublishingException& e) {
    QMessageBox::critical(this, "Ошибка", QString::fromStdString(e.what()));
}

void MainWindow::refreshGenres() {
    const bool wasBlocked = searchUi_.genres->blockSignals(true);
    searchUi_.genres->clear();
    searchUi_.genres->addItem("Все жанры");
    std::vector<std::string> genres;
    for (const auto& p : house_->publications())
        if (!util::containsValue(genres, p->getGenre()))
            genres.push_back(p->getGenre());
    std::ranges::sort(genres);
    for (const auto& g : genres) searchUi_.genres->addItem(QString::fromStdString(g));
    searchUi_.genres->blockSignals(wasBlocked);
}

void MainWindow::refreshAll() {
    if (catalogUi_.publicationTextChoice) {
        const int previous = catalogUi_.publicationTextChoice->currentData().toInt();
        catalogUi_.publicationTextChoice->clear();
        for (const auto& pub : house_->publications())
            catalogUi_.publicationTextChoice->addItem(QString::fromStdString(pub->getTitle()), pub->getId());
        const int index = catalogUi_.publicationTextChoice->findData(previous);
        if (index >= 0) catalogUi_.publicationTextChoice->setCurrentIndex(index);
    }
                                                                                             
    for (QLineEdit* edit : {searchUi_.authors, searchUi_.publications, searchUi_.printRequests}) {
        const bool wasBlocked = edit->blockSignals(true);
        edit->clear();
        edit->blockSignals(wasBlocked);
    }
    refreshGenres();
    sortPublicationsFromUi();
    sortContractsFromUi();
    sortPrintFromUi();
    models_.author->refresh();
    models_.publication->refresh();
    models_.contracts->refresh();
    models_.myContracts->setEmployeeId(employee_ ? employee_->getId() : 0);
    models_.genres->refresh();
    models_.shops->refresh();
    applyPrintFilters();
    MainWindowCatalog::refreshCatalog(*this);
    updateMyInfo();
    refreshStats();
}

void MainWindow::sortPublicationsFromUi() {
    house_->sortPublications(static_cast<PublicationSortKey>(searchUi_.publicationSort->currentData().toInt()),
                             searchUi_.publicationOrder->currentIndex() == 0);
}

void MainWindow::sortContractsFromUi() {
    house_->sortContracts(static_cast<ContractSortKey>(searchUi_.contractSort->currentData().toInt()),
                          searchUi_.contractOrder->currentIndex() == 0);
}

void MainWindow::sortPrintFromUi() {
    house_->sortPrintRequests(static_cast<PrintSortKey>(searchUi_.printSort->currentData().toInt()),
                              searchUi_.printOrder->currentIndex() == 0);
}

                                                      
void MainWindow::applyFilters() {
    const QString text = searchUi_.publications->text().trimmed();
    const bool byGenre = searchUi_.genres->currentIndex() > 0;
    const std::string genre = searchUi_.genres->currentText().toStdString();

    std::vector<PublicationPtr> list;
    if (!text.isEmpty()) {
        list = house_->searchByTitle(text.toStdString());
        if (byGenre)
            std::erase_if(list, [&genre](const PublicationPtr& p) { return p->getGenre() != genre; });
    } else if (byGenre) {
        list = house_->filterByGenre(genre);
    } else {
        list = house_->publications().getAll();
    }
    models_.publication->showOnly(list);
}

                                                        
void MainWindow::applyPrintFilters() {
    const std::string needle = util::toLowerUtf8(searchUi_.printRequests->text().trimmed().toStdString());
    const int status = searchUi_.printStatus->currentData().toInt();
    std::vector<PrintRequestPtr> list;
    for (const auto& r : house_->printRequests()) {
        if (status >= 0 && util::toUnderlying(r->getStatus()) != status) continue;
        if (!needle.empty()) {
            const std::string title =
                util::toLowerUtf8(house_->publications().findById(r->getPublicationId())->getTitle());
            if (!util::contains(title, needle)) continue;
        }
        list.push_back(r);
    }
    models_.printRequests->showOnly(list);
}

                                                            

bool MainWindow::exportPdf(const QString& html, const QMap<QString, QByteArray>& images,
                           const QString& defaultName, const QString& title) {
    const QString defaultPath =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultName;
    QString path = QFileDialog::getSaveFileName(this, "Сохранить PDF", defaultPath, "Документы PDF (*.pdf)");
    if (path.isEmpty()) return false;
    if (!path.endsWith(".pdf", Qt::CaseInsensitive)) path += ".pdf";

    if (QString error; !PdfExporter::exportHtml(html, images, path, title, &error)) {
        Logger::error("EXPORT", std::string("Не удалось сформировать PDF: ") + error.toStdString());
        QMessageBox::critical(this, "Ошибка", error);
        return false;
    }
    Logger::info("EXPORT", std::string("Сформирован PDF-документ: ") + title.toStdString());
    statusBar()->showMessage("PDF сохранён: " + path);
    if (QMessageBox::question(this, "PDF создан", "Файл сохранён:\n" + path + "\n\nОткрыть его?") ==
        QMessageBox::Yes)
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    return true;
}

                                                                               
void MainWindow::exportCsv(const QTableView* view, const QString& defaultName) {
    const QAbstractItemModel* model = view->model();
    QList<int> columns;
    QStringList headers;
    for (int c = 0; c < model->columnCount(); ++c) {
        if (view->isColumnHidden(c)) continue;
        const QString h = model->headerData(c, Qt::Horizontal).toString();
        if (h.isEmpty()) continue;                        
        columns << c;
        headers << h;
    }
    const QString defaultPath =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultName;
    const QString path = QFileDialog::getSaveFileName(this, "Экспорт в CSV", defaultPath, "Таблицы CSV (*.csv)");
    if (path.isEmpty()) return;

    auto quote = [](QString s) { return "\"" + s.replace("\"", "\"\"") + "\""; };
    QString text;
    QStringList line;
    for (const QString& h : headers) line << quote(h);
    text += line.join(";") + "\r\n";
    for (int row = 0; row < model->rowCount(); ++row) {
        line.clear();
        for (int c : columns) line << quote(model->data(model->index(row, c)).toString());
        text += line.join(";") + "\r\n";
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        Logger::error("EXPORT", std::string("Не удалось создать CSV-файл: ") + file.errorString().toStdString());
        QMessageBox::critical(this, "Ошибка", "Не удалось создать файл: " + path);
        return;
    }
    file.write(QByteArray::fromHex("EFBBBF"));
    file.write(text.toUtf8());
    file.close();
    Logger::info("EXPORT", std::format("Экспортирована таблица CSV: {}, строк={}",
                                       defaultName.toStdString(), model->rowCount()));
    statusBar()->showMessage(QString("Таблица сохранена: %1 (строк: %2)").arg(path).arg(model->rowCount()));
}

                                                         







                                                          







                                                           











                                                                               


                                                                 


                                                                                 


                                                        







                                                             







                                                                   







                                                                         




                                                           

void MainWindow::loadFromStorage() {
    MainWindowDataController::load(*this);
}

void MainWindowDataController::load(MainWindow& window) {
    if (!window.maybeSave()) return;
    try {
        window.house_->loadAll(*window.storage_);
    } catch (const PublishingException& error) {
        window.showError(error);
        return;
    }
    window.dirty_ = false;
    window.loadFailed_ = false;
    window.refreshAll();
    window.updateTitle();
    window.statusBar()->showMessage("Данные загружены из " + QString::fromStdString(window.storage_->dataDir()));
}

void MainWindow::loadSamples() {
    MainWindowDataController::loadSamples(*this);
}

void MainWindowDataController::loadSamples(MainWindow& window) {
    if (QMessageBox::question(&window, "Примеры данных",
                              "Текущие данные будут заменены примерами. Продолжить?") != QMessageBox::Yes)
        return;
    window.house_->loadSampleData();
    window.markDirty();
    window.refreshAll();
    window.statusBar()->showMessage("Загружены примеры данных");
}

// Catalog operations are isolated from MainWindow to keep the window class focused.
int MainWindowCatalog::selectedCatalogId(const MainWindow& window) {
    const auto items = window.catalogUi_.list->selectedItems();
    return items.isEmpty() ? -1 : items.first()->data(Qt::UserRole).toInt();
}

void MainWindowCatalog::refreshCatalog(MainWindow& window) {
    const int keep = selectedCatalogId(window);
    const std::string needle = util::toLowerUtf8(window.catalogUi_.search->text().trimmed().toStdString());
    const int filter = window.catalogUi_.filter->currentIndex();

    const bool wasBlocked = window.catalogUi_.list->blockSignals(true);
    window.catalogUi_.list->clear();
    QListWidgetItem* toSelect = nullptr;
    for (int pid : window.house_->catalogPublicationIds()) {
        const PublicationPtr pub = window.house_->findPublication(pid);
        const StockInfo info = window.house_->stockInfo(pid);
        const CatalogItem item = window.house_->catalogItem(pid);
        if (!matchesCatalogFilter(needle, filter, pub, info, item)) {
            continue;
        }

        const QString title = QString::fromStdString(pub->getTitle());
        const QString author = QString::fromStdString(window.house_->authors().findById(pub->getAuthorId())->getFullName());
        const QString stock = catalogStockSummary(info, item);

        auto entry = std::make_unique<QListWidgetItem>(
            QIcon(CoverRenderer::render(title, author, item.getCover(), QSize(128, 180))),
            title + "\n" + stock);
        entry->setData(Qt::UserRole, pid);
        entry->setToolTip(QString("%1\n%2\nЦена: %3 BYN").arg(title, author, QString::number(item.getPrice(), 'f', 2)));
        window.catalogUi_.list->addItem(entry.get());
        QListWidgetItem* entryPointer = entry.release();
        if (pid == keep) toSelect = entryPointer;
    }
    if (!toSelect && window.catalogUi_.list->count() > 0) toSelect = window.catalogUi_.list->item(0);
    if (toSelect) toSelect->setSelected(true);
    window.catalogUi_.list->blockSignals(wasBlocked);
    showCatalogDetails(window, selectedCatalogId(window));
}

void MainWindowCatalog::showCatalogDetails(MainWindow& window, int id) {
    if (id < 0) {
        window.catalogUi_.cover->setPixmap(QPixmap());
        window.catalogUi_.cover->setText("Выберите издание\nв каталоге");
        window.catalogUi_.information->setText(
            "Каталог пополняется, когда заявка на печать получает статус «Готова к выдаче» или «Выдана». "
            "Экземпляры поступают на склад, когда заявка выдана, а заказы покупателей уменьшают остаток.");
        window.models_.catalogOrders->setPublicationId(0);
        return;
    }
    try {
        const PublicationPtr pub = window.house_->findPublication(id);
        const CatalogItem item = window.house_->catalogItem(id);
        const StockInfo info = window.house_->stockInfo(id);
        const QString title = QString::fromStdString(pub->getTitle());
        const QString author = QString::fromStdString(window.house_->authors().findById(pub->getAuthorId())->getFullName());
        window.catalogUi_.cover->setPixmap(CoverRenderer::render(title, author, item.getCover(), QSize(220, 310)));

        const long long available = info.available();
        const bool low = info.received > 0 && available < item.getMinStock();
        QString color = "#2E6B34";
        if (available < 0) {
            color = "#B01E1E";
        } else if (low) {
            color = "#8A5A00";
        }
        QString remark;
        if (available < 0) remark = " — нехватка: заказов больше, чем принято на склад";
        else if (low) remark = QString(" — мало (порог %1)").arg(item.getMinStock());
        auto row = [](const QString& label, const QString& value) {
            return "<tr><td style='padding-right:14px;'>" + label + "</td><td align='right'><b>" + value + "</b></td></tr>";
        };
        QString html = QString("<h3 style='color:#7A1F2B;'>%1</h3>Автор: %2<br>Жанр: %3 · Год: %4<br>Цена: <b>%5 BYN</b>")
                           .arg(title.toHtmlEscaped(), author.toHtmlEscaped(),
                                QString::fromStdString(pub->getGenre()).toHtmlEscaped())
                           .arg(pub->getYear())
                           .arg(QString::number(item.getPrice(), 'f', 2));
        if (!item.getAnnotation().empty())
            html += "<br><i>" + QString::fromStdString(item.getAnnotation()).toHtmlEscaped() + "</i>";
        html += "<br><br><table>" + row("Напечатано всего", QString::number(info.printed) + " экз.") +
                row("Ожидает выдачи из типографии", QString::number(info.inTransit) + " экз.") +
                row("Принято на склад", QString::number(info.received) + " экз.") +
                row("Зарезервировано под заказы", QString::number(info.reserved) + " экз.") +
                row("Выдано покупателям", QString::number(info.shipped) + " экз.") + "</table>" +
                QString("<p style='color:%1;'>Доступно к заказу: <b>%2 экз.</b>%3</p>")
                    .arg(color).arg(available).arg(remark);
        window.catalogUi_.information->setText(html);
        window.models_.catalogOrders->setPublicationId(id);
    } catch (const PublishingException& e) {
        window.catalogUi_.information->setText(QString::fromStdString(e.what()));
    }
}

void MainWindowCatalog::setCatalogCover(MainWindow& window) {
    const int id = selectedCatalogId(window);
    if (id < 0) {
        QMessageBox::information(&window, "Обложка", "Выберите издание в каталоге.");
        return;
    }
    const QString path = QFileDialog::getOpenFileName(
        &window, "Выберите изображение обложки", QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        "Изображения (*.png *.jpg *.jpeg *.bmp *.gif *.webp)");
    if (path.isEmpty()) return;
    QImage image(path);
    if (image.isNull()) {
        QMessageBox::warning(&window, "Обложка", "Не удалось открыть изображение. Выберите файл PNG или JPG.");
        return;
    }
    if (image.width() > 600 || image.height() > 840)
        image = image.scaled(600, 840, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    try {
        window.house_->setCatalogCover(id, std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())));
        window.markDirty();
        refreshCatalog(window);
        window.statusBar()->showMessage("Обложка установлена");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowCatalog::clearCatalogCover(MainWindow& window) {
    const int id = selectedCatalogId(window);
    if (id < 0) {
        QMessageBox::information(&window, "Обложка", "Выберите издание в каталоге.");
        return;
    }
    try {
        window.house_->setCatalogCover(id, std::string());
        window.markDirty();
        refreshCatalog(window);
        window.statusBar()->showMessage("Обложка убрана, показывается заставка");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowCatalog::editCatalogItem(MainWindow& window) {
    const int id = selectedCatalogId(window);
    if (id < 0) {
        QMessageBox::information(&window, "Каталог", "Выберите издание в каталоге.");
        return;
    }
    try {
        const QString title = QString::fromStdString(window.house_->findPublication(id)->getTitle());
        CatalogItemDialog dialog(title, window.house_->catalogItem(id), &window);
        if (dialog.exec() != QDialog::Accepted) return;
        window.house_->updateCatalogItem(id, dialog.price(), dialog.minStock(), dialog.annotation());
        window.markDirty();
        refreshCatalog(window);
        window.statusBar()->showMessage("Данные каталога сохранены");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowCatalog::createCatalogOrder(MainWindow& window) {
    const int id = selectedCatalogId(window);
    if (id < 0 || !window.employee_) {
        QMessageBox::information(&window, "Заказ", "Выберите издание в каталоге.");
        return;
    }
    try {
        const bool guest = window.employee_->getPosition() == "Гость";
        const StockInfo info = window.house_->stockInfo(id);
        if (info.available() <= 0) {
            QMessageBox::information(&window, "Нет в наличии",
                                     guest ? "Свободных экземпляров этого издания сейчас нет. Загляните в каталог позже."
                                           : "Свободных экземпляров нет. Закажите допечатку или дождитесь выдачи тиража из типографии.");
            return;
        }
        const QString title = QString::fromStdString(window.house_->findPublication(id)->getTitle());
        CatalogOrderDialog dialog(title, info.available(), window.house_->catalogItem(id).getPrice(), &window);
        if (guest) dialog.setCustomer(QString::fromStdString(window.employee_->getFullName()));                              
        if (dialog.exec() != QDialog::Accepted) return;
        window.house_->createOrder(id, dialog.customer(), dialog.quantity(), window.employee_->getId(), util::todayIso());
        window.markDirty();
        window.refreshAll();
                                                                                
        if (guest && !window.saveData()) return;
        window.statusBar()->showMessage("Заказ оформлен, экземпляры зарезервированы");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowCatalog::reorderPrint(MainWindow& window) {
    const int id = selectedCatalogId(window);
    if (id < 0) {
        QMessageBox::information(&window, "Допечатка", "Выберите издание в каталоге.");
        return;
    }
    MainWindowActions::addPrintRequest(window, id);
}

void MainWindowCatalog::changeCatalogOrderStatus(MainWindow& window) {
    const int id = MainWindow::selectedId(window.catalogUi_.orders);
    if (id < 0) {
        QMessageBox::information(&window, "Статус заказа", "Выберите заказ в таблице.");
        return;
    }
    try {
        const CatalogOrderPtr order = window.house_->catalogOrders().findById(id);
        const auto next = allowedNext(order->getStatus());
        if (next.empty()) {
            QMessageBox::information(&window, "Статус заказа", "Заказ завершён, статус больше не меняется.");
            return;
        }
        QStringList items;
        for (OrderStatus st : next) items << QString::fromUtf8(toString(st));
        bool ok = false;
        const QString chosen = QInputDialog::getItem(&window, "Статус заказа", "Новый статус:", items, 0, false, &ok);
        if (!ok) return;
        window.house_->changeOrderStatus(id, next[items.indexOf(chosen)]);
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Статус заказа изменён");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowCatalog::deleteCatalogOrder(MainWindow& window, int orderId) {
    if (QMessageBox::question(&window, "Удаление заказа",
                              "Удалить заказ №" + QString::number(orderId) + "? Экземпляры вернутся в «доступно».") !=
        QMessageBox::Yes)
        return;
    try {
        window.house_->removeOrder(orderId);
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Заказ удалён");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

// Editorial submissions and review actions are isolated from the main window.
void MainWindowEditorial::submitWork(MainWindow& window) {
    SubmissionDialog dialog(&window);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString sourcePath = dialog.filePath();
    const QString directory = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                  .filePath("submissions");
    if (!QDir().mkpath(directory)) {
        Logger::warning("SUBMISSION", "Не удалось создать каталог для загружаемых произведений");
        QMessageBox::warning(&window, "Ошибка", "Не удалось создать папку для документов.");
        return;
    }

    const QString storedPath = QDir(directory).filePath(
        QUuid::createUuid().toString(QUuid::WithoutBraces) + ".docx");
    if (!QFile::copy(sourcePath, storedPath)) {
        Logger::warning("SUBMISSION", "Не удалось скопировать DOCX-файл в хранилище заявок");
        QMessageBox::warning(&window, "Ошибка", "Не удалось сохранить документ.");
        return;
    }

    QSettings settings;
    const int index = settings.beginReadArray("editorialSubmissions");
    settings.endArray();
    settings.beginWriteArray("editorialSubmissions");
    settings.setArrayIndex(index);
    settings.setValue("lastName", dialog.lastName());
    settings.setValue("firstName", dialog.firstName());
    settings.setValue("middleName", dialog.middleName());
    settings.setValue("author", dialog.lastName() + " " + dialog.firstName() + " " + dialog.middleName());
    settings.setValue("email", dialog.email());
    settings.setValue("phone", dialog.phone());
    settings.setValue("title", dialog.title());
    settings.setValue("genre", dialog.genre());
    settings.setValue("year", QDate::currentDate().year());
    settings.setValue("file", storedPath);
    settings.setValue("date", QDate::currentDate().toString(Qt::ISODate));
    settings.setValue("status", "На рассмотрении");
    settings.endArray();

    Logger::info("SUBMISSION", "Новое произведение добавлено в редакторскую очередь");
    refreshSubmissionTable(window);
    QMessageBox::information(&window, "Отправлено", "Документ передан редакции на рассмотрение.");
}

void MainWindowEditorial::refreshSubmissionTable(MainWindow& window) {
    if (!window.tableUi_.submissions) {
        return;
    }
    QSettings settings;
    const QList<QVariantMap> rows = readSubmissionRows(settings);
    window.tableUi_.submissions->setRowCount(rows.size());
    const std::array<QString, 4> keys{"author", "title", "date", "status"};
    for (int row = 0; row < rows.size(); ++row) {
        for (int column = 0; column < 4; ++column) {
            auto item = std::make_unique<QTableWidgetItem>(rows[row].value(keys[column]).toString());
            if (column == 0) {
                item->setData(Qt::UserRole, row);
            }
            window.tableUi_.submissions->setItem(row, column, item.get());
            item.release();
        }
    }
    window.tableUi_.submissions->viewport()->update();
}

void MainWindowEditorial::showSubmissionContextMenu(MainWindow& window, const QPoint& position) {
    const QModelIndex index = window.tableUi_.submissions->indexAt(position);
    if (!index.isValid()) {
        return;
    }
    window.tableUi_.submissions->selectRow(index.row());
    const bool admin = window.employee_ && window.employee_->getPosition() == "Главный администратор";
    QMenu menu(&window);
    const QAction* openAction = menu.addAction("Открыть DOCX");
    const QAction* approveAction = admin ? menu.addAction("Одобрить") : nullptr;
    const QAction* rejectAction = admin ? menu.addAction("Отклонить") : nullptr;
    const QAction* selectedAction = menu.exec(window.tableUi_.submissions->viewport()->mapToGlobal(position));
    if (selectedAction == openAction) {
        openSelectedSubmission(window);
    } else if (selectedAction == approveAction && approveAction) {
        changeSubmissionStatus(window, true);
    } else if (selectedAction == rejectAction && rejectAction) {
        changeSubmissionStatus(window, false);
    }
}

void MainWindowEditorial::openSelectedSubmission(MainWindow& window) {
    const int row = window.tableUi_.submissions->currentRow();
    if (row < 0 || !window.tableUi_.submissions->item(row, 0)) {
        return;
    }
    const int submissionIndex = window.tableUi_.submissions->item(row, 0)->data(Qt::UserRole).toInt();
    QSettings settings;
    const QList<QVariantMap> rows = readSubmissionRows(settings);
    if (submissionIndex < 0 || submissionIndex >= rows.size()) {
        return;
    }
    const QString path = rows[submissionIndex].value("file").toString();
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        Logger::warning("SUBMISSION", "Не удалось открыть документ из редакторской очереди: файл не найден");
        QMessageBox::warning(&window, "Документ", "Файл не найден.");
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    Logger::info("SUBMISSION", "Документ из редакторской очереди открыт для просмотра");
}

void MainWindowEditorial::changeSubmissionStatus(MainWindow& window, bool approved) {
    const int row = window.tableUi_.submissions->currentRow();
    if (row < 0 || !window.tableUi_.submissions->item(row, 0)) {
        return;
    }
    const int submissionIndex = window.tableUi_.submissions->item(row, 0)->data(Qt::UserRole).toInt();
    QSettings settings;
    QList<QVariantMap> rows = readSubmissionRows(settings);
    if (submissionIndex < 0 || submissionIndex >= rows.size()) {
        return;
    }

    QVariantMap& submission = rows[submissionIndex];
    const QString approvedStatus = "Одобрено редактором";
    if (approved && submission.value("status").toString() != approvedStatus) {
        try {
            window.house_->addAuthor(Author(0,
                submission.value("lastName").toString().toStdString(),
                submission.value("firstName").toString().toStdString(),
                submission.value("middleName").toString().toStdString(),
                submission.value("email").toString().toStdString(),
                submission.value("phone").toString().toStdString()));
            const int authorId = window.house_->authors().getAll().back()->getId();
            const std::string genre = submission.value("genre").toString().toStdString();
            if (!window.house_->genreExists(genre)) {
                window.house_->addGenre(genre);
            }
            window.house_->addPublication(std::make_shared<PrintBook>(PrintBookData{
                0, submission.value("title").toString().toStdString(), genre,
                submission.value("year", QDate::currentDate().year()).toInt(),
                authorId, 0, CoverType::Soft, 0}));
            const int publicationId = window.house_->publications().getAll().back()->getId();
            QSettings documentSettings;
            documentSettings.setValue(QString("publicationText/%1").arg(publicationId),
                                      submission.value("file").toString());
            window.markDirty();
            window.refreshAll();
        } catch (const PublishingException& error) {
            window.showError(error);
            return;
        }
    }

    submission.insert("status", approved ? approvedStatus : QStringLiteral("Отклонено редактором"));
    writeSubmissionRows(settings, rows);
    Logger::info("SUBMISSION", approved ? "Произведение одобрено; автор и издание добавлены"
                                         : "Произведение отклонено главным администратором");
    refreshSubmissionTable(window);
}

void MainWindowEditorial::deleteRejectedSubmissions(MainWindow& window) {
    QSettings settings;
    const QList<QVariantMap> rows = readSubmissionRows(settings);
    QList<QVariantMap> keptRows;
    QStringList removedFiles;
    const QString rejectedStatus = "Отклонено редактором";
    for (const QVariantMap& row : rows) {
        if (row.value("status").toString() == rejectedStatus) {
            removedFiles.append(row.value("file").toString());
        } else {
            keptRows.append(row);
        }
    }

    const int removedCount = rows.size() - keptRows.size();
    if (removedCount == 0) {
        QMessageBox::information(&window, "Редакторская очередь", "Отклонённых заявок в очереди нет.");
        return;
    }
    if (const auto answer = QMessageBox::question(
            &window, "Удаление заявок",
            QString("Удалить все отклонённые заявки (%1 шт.) из очереди? Это действие нельзя отменить.")
                .arg(removedCount));
        answer != QMessageBox::Yes) {
        return;
    }

    settings.beginGroup("publicationText");
    QSet<QString> usedFiles;
    for (const QString& key : settings.childKeys()) {
        usedFiles.insert(settings.value(key).toString());
    }
    settings.endGroup();
    for (const QString& path : removedFiles) {
        if (!path.isEmpty() && !usedFiles.contains(path)) {
            QFile::remove(path);
        }
    }

    writeSubmissionRows(settings, keptRows);
    refreshSubmissionTable(window);
    Logger::info("SUBMISSION", std::format("Удалены отклонённые заявки: {}", removedCount));
    window.statusBar()->showMessage(QString("Удалено отклонённых заявок: %1").arg(removedCount));
}

// Author, publication, contract, genre, shop and print actions are isolated here.
void MainWindowActions::addAuthor(MainWindow& window) {
    AuthorDialog dialog(&window);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        window.house_->addAuthor(dialog.getAuthor());
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Автор добавлен");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::editAuthor(MainWindow& window, int id) {
    try {
        const AuthorPtr author = window.house_->authors().findById(id);
        AuthorDialog dialog(&window, author.get());
        if (dialog.exec() != QDialog::Accepted) return;
        window.house_->updateAuthor(id, dialog.getAuthor());
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Данные автора изменены");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::deleteAuthor(MainWindow& window, int id) {
    try {
        const AuthorPtr author = window.house_->authors().findById(id);
        const auto [pubs, contracts] = window.house_->authorDependencies(id);
        QString text = "Удалить автора «" + QString::fromStdString(author->getFullName()) + "»?";
        if (pubs > 0 || contracts > 0)
            text += QString("\n\nВместе с ним будут удалены его издания (%1), договоры (%2) и заявки на печать этих изданий.")
                        .arg(pubs).arg(contracts);
        if (QMessageBox::question(&window, "Удаление автора", text) != QMessageBox::Yes) return;
        window.house_->removeAuthor(id);
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Автор удалён");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::addPublication(MainWindow& window) {
    if (window.house_->authors().size() == 0) {
        QMessageBox::information(&window, "Нет авторов", "Сначала добавьте хотя бы одного автора.");
        return;
    }
    if (window.house_->genres().size() == 0) {
        QMessageBox::information(&window, "Нет жанров", "Сначала добавьте жанр на вкладке «Жанры».");
        return;
    }
    PublicationDialog dialog(window.house_->authors(), window.house_->genres(), &window);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        const PublicationPtr publication = dialog.getPublication();
        window.house_->addPublication(publication);
        const QString storedPath = storePublicationDocx(dialog.docxPath());
        if (storedPath.isEmpty()) {
            window.house_->removePublication(publication->getId());
            QMessageBox::warning(&window, "Ошибка", "Не удалось сохранить DOCX-документ.");
            return;
        }
        QSettings().setValue(QString("publicationText/%1").arg(publication->getId()), storedPath);
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Издание добавлено");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::editPublication(MainWindow& window, int id) {
    try {
        const PublicationPtr pub = window.house_->findPublication(id);
        PublicationDialog dialog(window.house_->authors(), window.house_->genres(), &window, pub.get());
        if (dialog.exec() != QDialog::Accepted) return;
        const std::string note = window.house_->updatePublication(id, dialog.getPublication());
        if (!dialog.docxPath().isEmpty()) {
            const QString storedPath = storePublicationDocx(dialog.docxPath());
            if (storedPath.isEmpty()) {
                QMessageBox::warning(&window, "Ошибка", "Не удалось сохранить новый DOCX-документ.");
                return;
            }
            QSettings().setValue(QString("publicationText/%1").arg(id), storedPath);
        }
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage(QString("Данные издания изменены. ") + QString::fromStdString(note));
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::deletePublication(MainWindow& window, int id) {
    try {
        if (const PublicationPtr pub = window.house_->findPublication(id);
            QMessageBox::question(&window, "Удаление издания",
                                  "Удалить издание «" + QString::fromStdString(pub->getTitle()) +
                                      "» вместе с договорами и заявками на печать?") != QMessageBox::Yes)
            return;
        window.house_->removePublication(id);
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Издание удалено");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::signContract(MainWindow& window) {
    if (!window.employee_) return;
    if (window.house_->publications().size() == 0) {
        QMessageBox::information(&window, "Нет изданий", "Сначала добавьте издание.");
        return;
    }
    ContractDialog dialog(window.house_->authors(), window.house_->publications(), &window);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        window.house_->signContract(dialog.authorId(), dialog.publicationId(), dialog.royaltyPercent(),
                             dialog.signDate(), dialog.expiryDate(), window.employee_->getId());
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Договор заключён и добавлен на вкладку «Мои договоры»");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::editContract(MainWindow& window, int id) {
    if (id < 0) {
        QMessageBox::information(&window, "Изменение", "Выберите договор в таблице.");
        return;
    }
    try {
        const ContractPtr contract = window.house_->contracts().findById(id);
        ContractDialog dialog(window.house_->authors(), window.house_->publications(), &window, contract.get());
        if (dialog.exec() != QDialog::Accepted) return;
        window.house_->updateContract(id, dialog.authorId(), dialog.publicationId(), dialog.royaltyPercent(),
                               dialog.signDate(), dialog.expiryDate());
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Условия договора изменены");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::deleteContract(MainWindow& window, int id) {
    if (QMessageBox::question(&window, "Удаление договора",
                              "Удалить договор №" + QString::number(id) + "?") != QMessageBox::Yes)
        return;
    try {
        window.house_->removeContract(id);
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Договор удалён");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::changeContractStatus(MainWindow& window) {
    const int id = window.currentContractId();
    if (id < 0) {
        QMessageBox::information(&window, "Статус", "Выберите договор в таблице.");
        return;
    }
    QStringList items;
    for (ContractStatus s : kStatuses) items << QString::fromUtf8(toString(s));
    bool ok = false;
    const QString chosen = QInputDialog::getItem(&window, "Статус договора", "Новый статус:", items, 0,
                                                 false, &ok);
    if (!ok) return;
    try {
        window.house_->changeContractStatus(id, kStatuses[items.indexOf(chosen)]);
        window.markDirty();
        window.models_.contracts->refresh();
        window.models_.myContracts->refresh();
        window.statusBar()->showMessage("Статус изменён");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::calculateRoyalty(MainWindow& window) {
    const int id = window.currentContractId();
    if (id < 0) {
        QMessageBox::information(&window, "Гонорар", "Выберите договор в таблице.");
        return;
    }
    bool ok = false;
    const double revenue = QInputDialog::getDouble(&window, "Расчёт гонорара",
                                                   "Выручка от продаж (BYN):", 1000.0, 0.0, 1e9, 2, &ok);
    if (!ok) return;
    try {
        const double royalty = window.house_->calculateRoyalty(id, revenue);
        QMessageBox::information(&window, "Гонорар автора",
                                 "Гонорар по договору №" + QString::number(id) + ": " +
                                     QString::number(royalty, 'f', 2) + " BYN");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::saveReport(MainWindow& window) {
    const int id = window.currentContractId();
    if (id < 0) {
        QMessageBox::information(&window, "Отчёт", "Выберите договор в таблице.");
        return;
    }
    try {
        const std::string preparedBy =
            window.employee_ ? window.employee_->getFullName() + " (" + window.employee_->getPosition() + ")"
                      : std::string("гость (режим просмотра)");
        const std::string report = window.house_->buildContractReport(id, util::todayIso(), preparedBy);

        const QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) +
                                    QString("/Договор_%1_отчёт.txt").arg(id);
        const QString path = QFileDialog::getSaveFileName(&window, "Сохранить отчёт по договору",
                                                          defaultPath, "Текстовые файлы (*.txt)");
        if (path.isEmpty()) return;

        QByteArray data = QByteArray::fromStdString(report);
        data.replace("\n", "\r\n");                                                   
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            throw PublishingException("Не удалось создать файл: " + path.toStdString());
        file.write(QByteArray::fromHex("EFBBBF"));                                            
        file.write(data);
        file.close();
        window.statusBar()->showMessage("Отчёт сохранён: " + path);
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::saveContractPdf(MainWindow& window) {
    const int id = window.currentContractId();
    if (id < 0) {
        QMessageBox::information(&window, "Договор в PDF", "Выберите договор в таблице.");
        return;
    }
    try {
        const ContractPtr contract = window.house_->contracts().findById(id);
        const std::string preparedBy =
            window.employee_ ? window.employee_->getFullName() + ", " + window.employee_->getPosition() : std::string("гость");
        const QString html = QString::fromStdString(window.house_->buildContractHtml(id, util::todayIso(), preparedBy));

        QMap<QString, QByteArray> images;                                                
        if (contract->hasAuthorSignature())
            images["sig_author"] = QByteArray::fromStdString(contract->getAuthorSignature());
        if (contract->hasEmployeeSignature())
            images["sig_employee"] = QByteArray::fromStdString(contract->getEmployeeSignature());

        window.exportPdf(html, images, QString("Договор_%1.pdf").arg(id), QString("Авторский договор №%1").arg(id));
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::openSignatures(MainWindow& window) {
    const int id = window.currentContractId();
    if (id < 0) {
        QMessageBox::information(&window, "Подписи", "Выберите договор в таблице.");
        return;
    }
    try {
        const ContractPtr contract = window.house_->contracts().findById(id);
        QString employeeName = "сотрудник издательства";
        if (contract->getEmployeeId() != 0)
            employeeName = QString::fromStdString(
                window.house_->employees().findById(contract->getEmployeeId())->getFullName());
        else if (window.employee_)
            employeeName = QString::fromStdString(window.employee_->getFullName());

        const QString title = QString("Договор №%1: «%2»")
                                  .arg(id)
                                  .arg(QString::fromStdString(contract->getPublication()->getTitle()));
        SignatureDialog dialog(title, QString::fromStdString(contract->getAuthor()->getFullName()),
                               employeeName, contract->getAuthorSignature(),
                               contract->getEmployeeSignature(), window.employee_ == nullptr, &window);
        if (dialog.exec() != QDialog::Accepted || !window.employee_) return;
        window.house_->setContractSignatures(id, dialog.authorPng(), dialog.employeePng());
        window.markDirty();
        window.models_.contracts->refresh();
        window.models_.myContracts->refresh();
        window.statusBar()->showMessage("Подписи сохранены в договоре №" + QString::number(id));
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::addGenre(MainWindow& window) {
    GenreDialog dialog("Новый жанр", QString(), &window);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        window.house_->addGenre(dialog.name());
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Жанр добавлен");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::editGenre(MainWindow& window, int id) {
    try {
        const GenrePtr genre = window.house_->genres().findById(id);
        GenreDialog dialog("Изменение жанра", QString::fromStdString(genre->getName()), &window);
        if (dialog.exec() != QDialog::Accepted) return;
        window.house_->renameGenre(id, dialog.name());
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Жанр изменён");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::deleteGenre(MainWindow& window, int id) {
    try {
        if (const GenrePtr genre = window.house_->genres().findById(id);
            QMessageBox::question(&window, "Удаление жанра",
                                  "Удалить жанр «" + QString::fromStdString(genre->getName()) + "»?") !=
                QMessageBox::Yes)
            return;
        window.house_->removeGenre(id);
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Жанр удалён");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::addShop(MainWindow& window) {
    PrintShopDialog dialog(&window);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        window.house_->addPrintShop(dialog.name(), dialog.city(), dialog.address(), dialog.pricePerPage(), dialog.setupFee());
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Типография добавлена");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::editShop(MainWindow& window, int id) {
    try {
        const PrintShopPtr shop = window.house_->printShops().findById(id);
        PrintShopDialog dialog(&window, shop.get());
        if (dialog.exec() != QDialog::Accepted) return;
        window.house_->updatePrintShop(id, dialog.name(), dialog.city(), dialog.address(), dialog.pricePerPage(),
                                dialog.setupFee());
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Данные типографии изменены (сметы заявок пересчитаны)");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::deleteShop(MainWindow& window, int id) {
    try {
        if (const PrintShopPtr shop = window.house_->printShops().findById(id);
            QMessageBox::question(&window, "Удаление типографии",
                                  "Удалить типографию «" + QString::fromStdString(shop->getName()) + "»?") !=
                QMessageBox::Yes)
            return;
        window.house_->removePrintShop(id);
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Типография удалена");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::addPrintRequest(MainWindow& window, int preselectPublication) {
    if (!window.employee_) return;
    bool hasPrintBook = false;
    for (const auto& p : window.house_->publications())
        if (dynamic_cast<const PrintBook*>(p.get())) hasPrintBook = true;
    if (!hasPrintBook) {
        QMessageBox::information(&window, "Нет изданий для печати",
                                 "Для заявки нужна печатная книга. Добавьте её на вкладке «Издания».");
        return;
    }
    if (window.house_->printShops().size() == 0) {
        QMessageBox::information(&window, "Нет типографий", "Сначала добавьте типографию на вкладке «Типографии».");
        return;
    }
    PrintRequestDialog dialog(*window.house_, &window);
    if (preselectPublication > 0) dialog.selectPublication(preselectPublication);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        window.house_->createPrintRequest({dialog.publicationId(), dialog.shopId(), dialog.copies(), dialog.binding(),
                                    dialog.priority(), dialog.extraCosts(), dialog.note()}, window.employee_->getId(),
                                   util::todayIso());
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Заявка на печать создана");
        if (preselectPublication > 0) window.tabUi_.tabs->setCurrentWidget(window.tabUi_.printTab);                                   
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::editPrintRequest(MainWindow& window, int id) {
    if (id < 0) {
        QMessageBox::information(&window, "Изменение", "Выберите заявку в таблице.");
        return;
    }
    try {
        const PrintRequestPtr request = window.house_->printRequests().findById(id);
        PrintRequestDialog dialog(*window.house_, &window, request.get());
        if (dialog.exec() != QDialog::Accepted) return;
        const std::string description = window.house_->editPrintRequest(id, dialog.data(), window.employee_ ? window.employee_->getId() : 0,
                                                                 util::todayIso());
        if (description.empty()) {
            window.statusBar()->showMessage("Изменений нет");
            return;
        }
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Заявка изменена: " + QString::fromStdString(description));
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::deletePrintRequest(MainWindow& window, int id) {
    if (QMessageBox::question(&window, "Удаление заявки",
                              "Удалить заявку на печать №" + QString::number(id) + "?") != QMessageBox::Yes)
        return;
    try {
        window.house_->removePrintRequest(id);
        window.markDirty();
        window.refreshAll();
        window.statusBar()->showMessage("Заявка удалена");
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

void MainWindowActions::openTracking(MainWindow& window, int id) {
    if (id < 0) {
        QMessageBox::information(&window, "Заявка", "Выберите заявку в таблице.");
        return;
    }
    PrintTrackingDialog dialog(*window.house_, id, window.employee_ ? window.employee_->getId() : 0, window.employee_ != nullptr, &window);
    QObject::connect(&dialog, &PrintTrackingDialog::changed, &window, [&window] { window.markDirty(); });
    QObject::connect(&dialog, &PrintTrackingDialog::exportRequested, &window, [&window](int requestId) {
        MainWindowActions::savePrintOrderPdf(window, requestId);
    });
    dialog.exec();
    window.refreshAll();
}

void MainWindowActions::savePrintOrderPdf(MainWindow& window, int id) {
    if (id < 0) {
        QMessageBox::information(&window, "Заказ-наряд", "Выберите заявку в таблице.");
        return;
    }
    try {
        const std::string preparedBy =
            window.employee_ ? window.employee_->getFullName() + ", " + window.employee_->getPosition() : std::string("гость");
        const QString html =
            QString::fromStdString(window.house_->buildPrintOrderHtml(id, util::todayIso(), preparedBy));
        window.exportPdf(html, {}, QString("Заказ-наряд_%1.pdf").arg(id), QString("Заказ-наряд на печать №%1").arg(id));
    } catch (const PublishingException& e) {
        window.showError(e);
    }
}

// Widget construction and UI wiring are isolated from MainWindow state management.
QTableView* MainWindowUiBuilder::createView(MainWindow& window, QAbstractItemModel* model, int stretchColumn) {
    auto* view = makeQtOwned<QTableView>(&window);
    view->setModel(model);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->setAlternatingRowColors(true);
    view->verticalHeader()->setVisible(false);
    QHeaderView* header = view->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setStretchLastSection(false);
    if (stretchColumn >= 0) header->setSectionResizeMode(stretchColumn, QHeaderView::Stretch);
    return view;
}

void MainWindowUiBuilder::addRowButton(const MainWindow& window, QTableView* view, int column, const QString& text, const std::function<void(int)>& action) {
    auto* delegate = makeQtOwned<ButtonDelegate>(view, text);
    view->setItemDelegateForColumn(column, delegate);
    QObject::connect(delegate, &ButtonDelegate::clicked, &window, [&window, view, action](const QModelIndex& index) {
        const int id =
            view->model()->data(view->model()->index(index.row(), 0), Qt::UserRole).toInt();
                                                                                       
        QTimer::singleShot(0, &window, [action, id] { action(id); });
    });
}

void MainWindowUiBuilder::buildUi(MainWindow& window) {
    window.resize(1280, 720);

    window.actionUi_.save = makeQtOwned<QAction>(&window, "Сохранить");
    window.actionUi_.save->setShortcut(QKeySequence::Save);
    QObject::connect(window.actionUi_.save, &QAction::triggered, &window, [&window] { window.saveData(); });
    window.actionUi_.samples = makeQtOwned<QAction>(&window, "Загрузить примеры данных");
    QObject::connect(window.actionUi_.samples, &QAction::triggered, &window, [&window] { window.loadSamples(); });
    auto* switchAction = makeQtOwned<QAction>(&window, "Сменить пользователя");
    QObject::connect(switchAction, &QAction::triggered, &window, [&window] { window.switchUser(); });
    auto* exitAction = makeQtOwned<QAction>(&window, "Выход");
    QObject::connect(exitAction, &QAction::triggered, &window, &QWidget::close);
    QMenu* fileMenu = window.menuBar()->addMenu("Файл");
    fileMenu->addAction(window.actionUi_.save);
    fileMenu->addAction(window.actionUi_.samples);
    fileMenu->addSeparator();
    fileMenu->addAction(switchAction);
    fileMenu->addAction(exitAction);

    window.tabUi_.tabs = makeQtOwned<QTabWidget>(&window);
    MainWindowUiBuilder::buildAuthorTab(window);
    MainWindowUiBuilder::buildPublicationTab(window);
    MainWindowUiBuilder::buildContractTab(window);
    MainWindowUiBuilder::buildMyContractTab(window);
    MainWindowUiBuilder::buildPrintTab(window);
    MainWindowUiBuilder::buildCatalogTab(window);
    MainWindowUiBuilder::buildShopTab(window);
    MainWindowUiBuilder::buildGenreTab(window);
    MainWindowUiBuilder::buildStatisticsTab(window);
    MainWindowUiBuilder::buildProposalTab(window);
    MainWindowUiBuilder::buildReviewTab(window);
    MainWindowUiBuilder::buildStaffTab(window);

    QWidget* navigation = MainWindowUiBuilder::buildNavigation(window);
    MainWindowUiBuilder::buildContextMenus(window);
    MainWindowUiBuilder::buildCentralWidget(window, navigation);
}

void MainWindowUiBuilder::buildAuthorTab(MainWindow& window) {
    window.tableUi_.authors = MainWindowUiBuilder::createView(window, window.models_.author, AuthorTableModel::ColEmail);
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.authors, AuthorTableModel::ColDelete, "Удалить", [&window](int id) { MainWindowActions::deleteAuthor(window, id); });
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.authors, AuthorTableModel::ColEdit, "Изменить", [&window](int id) { MainWindowActions::editAuthor(window, id); });

    auto* addAuthorBtn = makeAddButton("+ Добавить автора", &window); addAuthorBtn->setObjectName("addAuthorBtn");
    QObject::connect(addAuthorBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::addAuthor(window); });
    window.actionUi_.editOnly << addAuthorBtn;
    window.searchUi_.authors = makeQtOwned<QLineEdit>(&window);
    window.searchUi_.authors->setPlaceholderText("Поиск по ФИО (слова можно вводить в любом порядке)…");
    window.searchUi_.authors->setClearButtonEnabled(true);
    InputRules::nameField(window.searchUi_.authors, 100);
    QObject::connect(window.searchUi_.authors, &QLineEdit::textChanged, &window, [&window] {
        const QString text = window.searchUi_.authors->text().trimmed();
        window.models_.author->showOnly(text.isEmpty() ? window.house_->authors().getAll()
                                              : window.house_->searchAuthors(text.toStdString()));
    });

    auto* authorTab = makeQtOwned<QWidget>(&window);
    auto* authorLayout = makeWidgetLayout<QVBoxLayout>(authorTab);
    auto* authorTop = makeNestedLayout<QHBoxLayout>(authorLayout);
    authorTop->addWidget(addAuthorBtn);
    authorTop->addSpacing(16);
    authorTop->addWidget(makeQtOwned<QLabel>(&window, "Поиск:"));
    authorTop->addWidget(window.searchUi_.authors, 1);
    
    authorLayout->addWidget(window.tableUi_.authors);
    window.tabUi_.tabs->addTab(authorTab, "Авторы");
}

void MainWindowUiBuilder::buildPublicationTab(MainWindow& window) {
    window.tableUi_.publications = MainWindowUiBuilder::createView(window, window.models_.publication, PublicationTableModel::ColTitle);
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.publications, PublicationTableModel::ColDelete, "Удалить",
                 [&window](int id) { MainWindowActions::deletePublication(window, id); });
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.publications, PublicationTableModel::ColEdit, "Изменить",
                 [&window](int id) { MainWindowActions::editPublication(window, id); });

    auto* addPubBtn = makeAddButton("+ Добавить издание", &window); addPubBtn->setObjectName("addPubBtn");
    QObject::connect(addPubBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::addPublication(window); });
    window.actionUi_.editOnly << addPubBtn;
    window.searchUi_.publications = makeQtOwned<QLineEdit>(&window);
    window.searchUi_.publications->setPlaceholderText("Поиск по названию…");
    window.searchUi_.publications->setClearButtonEnabled(true);
    window.searchUi_.genres = makeQtOwned<QComboBox>(&window);
    window.refreshGenres();
    window.searchUi_.publicationSort = makeQtOwned<QComboBox>(&window);
    window.searchUi_.publicationOrder = makeQtOwned<QComboBox>(&window);
    fillSortBoxes(window.searchUi_.publicationSort, window.searchUi_.publicationOrder,
                  {{"По номеру (ID)", util::toUnderlying(PublicationSortKey::Id)},
                   {"По названию", util::toUnderlying(PublicationSortKey::Title)},
                   {"По автору", util::toUnderlying(PublicationSortKey::Author)},
                   {"По жанру", util::toUnderlying(PublicationSortKey::Genre)},
                   {"По году издания", util::toUnderlying(PublicationSortKey::Year)},
                   {"По типу издания", util::toUnderlying(PublicationSortKey::Type)},
                   {"По себестоимости", util::toUnderlying(PublicationSortKey::Cost)},
                   {"По сроку производства", util::toUnderlying(PublicationSortKey::Days)}});
    QObject::connect(window.searchUi_.publications, &QLineEdit::textChanged, &window, [&window] { window.applyFilters(); });
    QObject::connect(window.searchUi_.genres, QOverload<int>::of(&QComboBox::currentIndexChanged), &window,
            [&window](int) { window.applyFilters(); });
    auto onPubSort = [&window](int) {
        window.sortPublicationsFromUi();
        window.applyFilters();                                                         
    };
    QObject::connect(window.searchUi_.publicationSort, QOverload<int>::of(&QComboBox::currentIndexChanged), &window, onPubSort);
    QObject::connect(window.searchUi_.publicationOrder, QOverload<int>::of(&QComboBox::currentIndexChanged), &window, onPubSort);
    auto* pubCsvBtn = makeQtOwned<QPushButton>(&window, "Экспорт в CSV");
    QObject::connect(pubCsvBtn, &QPushButton::clicked, &window, [&window] { window.exportCsv(window.tableUi_.publications, "Издания.csv"); });

    auto* pubTab = makeQtOwned<QWidget>(&window);
    auto* pubLayout = makeWidgetLayout<QVBoxLayout>(pubTab);
    auto* pubTop = makeNestedLayout<QHBoxLayout>(pubLayout);
    pubTop->addWidget(addPubBtn);
    pubTop->addSpacing(16);
    pubTop->addWidget(makeQtOwned<QLabel>(&window, "Поиск:"));
    pubTop->addWidget(window.searchUi_.publications, 1);
    pubTop->addWidget(makeQtOwned<QLabel>(&window, "Жанр:"));
    pubTop->addWidget(window.searchUi_.genres);
    pubTop->addWidget(pubCsvBtn);
    
    auto* pubSortRow = makeNestedLayout<QHBoxLayout>(pubLayout);
    pubSortRow->addWidget(makeQtOwned<QLabel>(&window, "Сортировка:"));
    pubSortRow->addWidget(window.searchUi_.publicationSort);
    pubSortRow->addWidget(window.searchUi_.publicationOrder);
    pubSortRow->addStretch();
    
    pubLayout->addWidget(window.tableUi_.publications);
    window.tabUi_.tabs->addTab(pubTab, "Издания");
}

void MainWindowUiBuilder::buildContractTab(MainWindow& window) {
    window.tableUi_.contracts = MainWindowUiBuilder::createView(window, window.models_.contracts, ContractTableModel::ColPublication);
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.contracts, window.models_.contracts->columnOf(ContractTableModel::ColDelete), "Удалить",
                 [&window](int id) { MainWindowActions::deleteContract(window, id); });
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.contracts, window.models_.contracts->columnOf(ContractTableModel::ColEdit), "Изменить",
                 [&window](int id) { MainWindowActions::editContract(window, id); });

    auto* signBtn = makeAddButton("+ Заключить договор", &window); signBtn->setObjectName("signBtn");
    QObject::connect(signBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::signContract(window); });
    window.actionUi_.editOnly << signBtn;
    window.searchUi_.contractSort = makeQtOwned<QComboBox>(&window);
    window.searchUi_.contractOrder = makeQtOwned<QComboBox>(&window);
    fillSortBoxes(window.searchUi_.contractSort, window.searchUi_.contractOrder,
                  {{"По номеру договора", util::toUnderlying(ContractSortKey::Id)},
                   {"По автору", util::toUnderlying(ContractSortKey::AuthorName)},
                   {"По изданию", util::toUnderlying(ContractSortKey::PublicationTitle)},
                   {"По роялти", util::toUnderlying(ContractSortKey::Royalty)},
                   {"По дате подписания", util::toUnderlying(ContractSortKey::SignDate)},
                   {"По сроку действия", util::toUnderlying(ContractSortKey::ExpiryDate)},
                   {"По статусу", util::toUnderlying(ContractSortKey::Status)}});
    auto onContractSort = [&window](int) {
        window.sortContractsFromUi();
        window.models_.contracts->refresh();
        window.models_.myContracts->refresh();
    };
    QObject::connect(window.searchUi_.contractSort, QOverload<int>::of(&QComboBox::currentIndexChanged), &window, onContractSort);
    QObject::connect(window.searchUi_.contractOrder, QOverload<int>::of(&QComboBox::currentIndexChanged), &window, onContractSort);
    QObject::connect(window.tableUi_.contracts, &QTableView::doubleClicked, &window, [&window](const QModelIndex&) {
        if (window.employee_ && window.employee_->getPosition() == "Главный администратор") MainWindowActions::editContract(window, MainWindow::selectedId(window.tableUi_.contracts));
    });

    auto* statusBtn = makeQtOwned<QPushButton>(&window, "Изменить статус"); statusBtn->setObjectName("statusBtn");
    auto* signaturesBtn = makeQtOwned<QPushButton>(&window, "Подписи договора"); signaturesBtn->setObjectName("contractSignaturesBtn");
    auto* pdfBtn = makeQtOwned<QPushButton>(&window, "Договор в PDF"); pdfBtn->setObjectName("contractPdfBtn");
    auto* contractCsvBtn = makeQtOwned<QPushButton>(&window, "Экспорт в CSV"); contractCsvBtn->setObjectName("contractCsvBtn");
    QObject::connect(statusBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::changeContractStatus(window); });
    QObject::connect(signaturesBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::openSignatures(window); });
    QObject::connect(pdfBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::saveContractPdf(window); });
    QObject::connect(contractCsvBtn, &QPushButton::clicked, &window, [&window] { window.exportCsv(window.tableUi_.contracts, "Договоры.csv"); });
    window.actionUi_.editOnly << statusBtn;

    auto* contractTab = makeQtOwned<QWidget>(&window);
    auto* contractLayout = makeWidgetLayout<QVBoxLayout>(contractTab);
    auto* contractTop = makeNestedLayout<QHBoxLayout>(contractLayout);
    contractTop->addWidget(signBtn);
    contractTop->addSpacing(16);
    contractTop->addWidget(makeQtOwned<QLabel>(&window, "Сортировка:"));
    contractTop->addWidget(window.searchUi_.contractSort);
    contractTop->addWidget(window.searchUi_.contractOrder);
    contractTop->addStretch();
    
    contractLayout->addWidget(window.tableUi_.contracts);
    auto* contractBottom = makeNestedLayout<QHBoxLayout>(contractLayout);
    contractBottom->addWidget(statusBtn);
    contractBottom->addWidget(signaturesBtn);
    contractBottom->addWidget(pdfBtn);
    contractBottom->addStretch();
    contractBottom->addWidget(contractCsvBtn);
    
    window.tabUi_.tabs->addTab(contractTab, "Договоры");
}

void MainWindowUiBuilder::buildMyContractTab(MainWindow& window) {
    window.tableUi_.myContracts = MainWindowUiBuilder::createView(window, window.models_.myContracts, ContractTableModel::ColPublication);
    window.userUi_.myInformation = makeQtOwned<QLabel>(&window);
    window.userUi_.myInformation->setWordWrap(true);
    window.userUi_.myInformation->setStyleSheet("padding: 6px;");
    auto* mySignaturesBtn = makeQtOwned<QPushButton>(&window, "Подписи договора"); mySignaturesBtn->setObjectName("myContractSignaturesBtn");
    auto* myPdfBtn = makeQtOwned<QPushButton>(&window, "Договор в PDF"); myPdfBtn->setObjectName("myContractPdfBtn");
    QObject::connect(mySignaturesBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::openSignatures(window); });
    QObject::connect(myPdfBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::saveContractPdf(window); });
    window.tabUi_.myTab = makeQtOwned<QWidget>(&window);
    auto* myLayout = makeWidgetLayout<QVBoxLayout>(window.tabUi_.myTab);
    myLayout->addWidget(window.userUi_.myInformation);
    myLayout->addWidget(window.tableUi_.myContracts);
    auto* myBottom = makeNestedLayout<QHBoxLayout>(myLayout);
    myBottom->addWidget(mySignaturesBtn);
    myBottom->addWidget(myPdfBtn);
    myBottom->addStretch();
    
    window.tabUi_.tabs->addTab(window.tabUi_.myTab, "Мои договоры");
}

void MainWindowUiBuilder::buildPrintTab(MainWindow& window) {
    window.tableUi_.printRequests = MainWindowUiBuilder::createView(window, window.models_.printRequests, PrintRequestTableModel::ColPublication);
    window.tableUi_.printRequests->setItemDelegateForColumn(PrintRequestTableModel::ColProgress, makeQtOwned<ProgressDelegate>(window.tableUi_.printRequests));
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.printRequests, PrintRequestTableModel::ColDelete, "Удалить", [&window](int id) { MainWindowActions::deletePrintRequest(window, id); });
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.printRequests, PrintRequestTableModel::ColEdit, "Изменить", [&window](int id) { MainWindowActions::editPrintRequest(window, id); });
    QObject::connect(window.tableUi_.printRequests, &QTableView::doubleClicked, &window, [&window](const QModelIndex&) {
        MainWindowActions::openTracking(window, MainWindow::selectedId(window.tableUi_.printRequests));
    });

    auto* addPrintBtn = makeAddButton("+ Новая заявка на печать", &window); addPrintBtn->setObjectName("addPrintBtn");
    QObject::connect(addPrintBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::addPrintRequest(window); });
    window.actionUi_.editOnly << addPrintBtn;
    window.searchUi_.printRequests = makeQtOwned<QLineEdit>(&window);
    window.searchUi_.printRequests->setPlaceholderText("Поиск по названию издания…");
    window.searchUi_.printRequests->setClearButtonEnabled(true);
    window.searchUi_.printStatus = makeQtOwned<QComboBox>(&window);
    window.searchUi_.printStatus->addItem("Все статусы", -1);
    for (int s = 0; s <= 6; ++s) window.searchUi_.printStatus->addItem(QString::fromUtf8(toString(static_cast<PrintStatus>(s))), s);
    window.searchUi_.printSort = makeQtOwned<QComboBox>(&window);
    window.searchUi_.printOrder = makeQtOwned<QComboBox>(&window);
    fillSortBoxes(window.searchUi_.printSort, window.searchUi_.printOrder,
                  {{"По номеру заявки", util::toUnderlying(PrintSortKey::Id)},
                   {"По изданию", util::toUnderlying(PrintSortKey::Publication)},
                   {"По статусу", util::toUnderlying(PrintSortKey::Status)},
                   {"По сроку готовности", util::toUnderlying(PrintSortKey::Planned)},
                   {"По ходу печати", util::toUnderlying(PrintSortKey::Progress)},
                   {"По смете", util::toUnderlying(PrintSortKey::Estimate)},
                   {"По затратам", util::toUnderlying(PrintSortKey::Spent)}});
    QObject::connect(window.searchUi_.printRequests, &QLineEdit::textChanged, &window, [&window] { window.applyPrintFilters(); });
    QObject::connect(window.searchUi_.printStatus, QOverload<int>::of(&QComboBox::currentIndexChanged), &window,
            [&window](int) { window.applyPrintFilters(); });
    auto onPrintSort = [&window](int) {
        window.sortPrintFromUi();
        window.applyPrintFilters();
    };
    QObject::connect(window.searchUi_.printSort, QOverload<int>::of(&QComboBox::currentIndexChanged), &window, onPrintSort);
    QObject::connect(window.searchUi_.printOrder, QOverload<int>::of(&QComboBox::currentIndexChanged), &window, onPrintSort);

    auto* openPrintBtn = makeQtOwned<QPushButton>(&window, "Отследить заявку");
    auto* printPdfBtn = makeQtOwned<QPushButton>(&window, "Заказ-наряд в PDF");
    auto* printCsvBtn = makeQtOwned<QPushButton>(&window, "Экспорт в CSV");
    QObject::connect(openPrintBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::openTracking(window, MainWindow::selectedId(window.tableUi_.printRequests)); });
    QObject::connect(printPdfBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::savePrintOrderPdf(window, MainWindow::selectedId(window.tableUi_.printRequests)); });
    QObject::connect(printCsvBtn, &QPushButton::clicked, &window, [&window] { window.exportCsv(window.tableUi_.printRequests, "Заявки_на_печать.csv"); });

    auto* printTab = makeQtOwned<QWidget>(&window);
    window.tabUi_.printTab = printTab;
    auto* printLayout = makeWidgetLayout<QVBoxLayout>(printTab);
    auto* printTop = makeNestedLayout<QHBoxLayout>(printLayout);
    printTop->addWidget(addPrintBtn);
    printTop->addSpacing(16);
    printTop->addWidget(makeQtOwned<QLabel>(&window, "Поиск:"));
    printTop->addWidget(window.searchUi_.printRequests, 1);
    printTop->addWidget(makeQtOwned<QLabel>(&window, "Статус:"));
    printTop->addWidget(window.searchUi_.printStatus);
    
    auto* printSortRow = makeNestedLayout<QHBoxLayout>(printLayout);
    printSortRow->addWidget(makeQtOwned<QLabel>(&window, "Сортировка:"));
    printSortRow->addWidget(window.searchUi_.printSort);
    printSortRow->addWidget(window.searchUi_.printOrder);
    printSortRow->addStretch();
    
    printLayout->addWidget(window.tableUi_.printRequests);
    auto* printBottom = makeNestedLayout<QHBoxLayout>(printLayout);
    printBottom->addWidget(openPrintBtn);
    printBottom->addWidget(printPdfBtn);
    printBottom->addStretch();
    printBottom->addWidget(printCsvBtn);
    
    window.tabUi_.tabs->addTab(printTab, "Заявки на печать");
}

void MainWindowUiBuilder::buildCatalogTab(MainWindow& window) {
    window.catalogUi_.orders = MainWindowUiBuilder::createView(window, window.models_.catalogOrders, CatalogOrderTableModel::ColCustomer);
    MainWindowUiBuilder::addRowButton(window, window.catalogUi_.orders, CatalogOrderTableModel::ColDelete, "Удалить",
                 [&window](int id) { MainWindowCatalog::deleteCatalogOrder(window, id); });
    window.catalogUi_.search = makeQtOwned<QLineEdit>(&window);
    window.catalogUi_.search->setPlaceholderText("Поиск по названию…");
    window.catalogUi_.search->setClearButtonEnabled(true);
    window.catalogUi_.filter = makeQtOwned<QComboBox>(&window);
    window.catalogUi_.filter->addItems({"Все издания", "В наличии", "Мало на складе", "Нет в наличии",
                                 "Ожидают выдачи из типографии"});
    QObject::connect(window.catalogUi_.search, &QLineEdit::textChanged, &window, [&window] { MainWindowCatalog::refreshCatalog(window); });
    QObject::connect(window.catalogUi_.filter, QOverload<int>::of(&QComboBox::currentIndexChanged), &window,
            [&window](int) { MainWindowCatalog::refreshCatalog(window); });

    window.catalogUi_.list = makeQtOwned<QListWidget>(&window);
    window.catalogUi_.list->setViewMode(QListView::IconMode);
    window.catalogUi_.list->setIconSize(QSize(128, 180));
    window.catalogUi_.list->setGridSize(QSize(176, 292));
    window.catalogUi_.list->setResizeMode(QListView::Adjust);
    window.catalogUi_.list->setMovement(QListView::Static);
    window.catalogUi_.list->setWordWrap(true);
    window.catalogUi_.list->setSpacing(6);
    window.catalogUi_.list->setUniformItemSizes(true);
    window.catalogUi_.list->setSelectionMode(QAbstractItemView::SingleSelection);
    QObject::connect(window.catalogUi_.list, &QListWidget::itemSelectionChanged, &window,
            [&window] { MainWindowCatalog::showCatalogDetails(window, MainWindowCatalog::selectedCatalogId(window)); });

    window.catalogUi_.cover = makeQtOwned<QLabel>(&window);
    window.catalogUi_.cover->setFixedSize(220, 310);
    window.catalogUi_.cover->setAlignment(Qt::AlignCenter);
    window.catalogUi_.information = makeQtOwned<QLabel>(&window);
    window.catalogUi_.information->setWordWrap(true);
    window.catalogUi_.information->setTextFormat(Qt::RichText);
    window.catalogUi_.information->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    auto* coverBtn = makeQtOwned<QPushButton>(&window, "Сменить обложку…"); coverBtn->setObjectName("coverBtn");
    auto* clearCoverBtn = makeQtOwned<QPushButton>(&window, "Убрать обложку"); clearCoverBtn->setObjectName("clearCoverBtn");
    auto* dataBtn = makeQtOwned<QPushButton>(&window, "Данные каталога…"); dataBtn->setObjectName("dataBtn");
    auto* orderBtn = makeAddButton("+ Заказать экземпляры", &window); orderBtn->setObjectName("orderBtn");
    auto* reorderBtn = makeQtOwned<QPushButton>(&window, "Заказать допечатку…"); reorderBtn->setObjectName("reorderBtn");
    auto* orderStatusBtn = makeQtOwned<QPushButton>(&window, "Статус заказа…"); orderStatusBtn->setObjectName("orderStatusBtn");
    QObject::connect(coverBtn, &QPushButton::clicked, &window, [&window] { MainWindowCatalog::setCatalogCover(window); });
    QObject::connect(clearCoverBtn, &QPushButton::clicked, &window, [&window] { MainWindowCatalog::clearCatalogCover(window); });
    QObject::connect(dataBtn, &QPushButton::clicked, &window, [&window] { MainWindowCatalog::editCatalogItem(window); });
    QObject::connect(orderBtn, &QPushButton::clicked, &window, [&window] { MainWindowCatalog::createCatalogOrder(window); });
    QObject::connect(reorderBtn, &QPushButton::clicked, &window, [&window] { MainWindowCatalog::reorderPrint(window); });
    QObject::connect(orderStatusBtn, &QPushButton::clicked, &window, [&window] { MainWindowCatalog::changeCatalogOrderStatus(window); });
    window.actionUi_.editOnly << coverBtn << clearCoverBtn << dataBtn << orderBtn << reorderBtn << orderStatusBtn;

    auto* leftPanel = makeQtOwned<QWidget>(&window);
    auto* leftLayout = makeWidgetLayout<QVBoxLayout>(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    auto* leftTop = makeNestedLayout<QHBoxLayout>(leftLayout);
    leftTop->addWidget(makeQtOwned<QLabel>(&window, "Поиск:"));
    leftTop->addWidget(window.catalogUi_.search, 1);
    leftTop->addWidget(window.catalogUi_.filter);
    
    leftLayout->addWidget(window.catalogUi_.list, 1);

    auto* rightPanel = makeQtOwned<QWidget>(&window);
    auto* rightLayout = makeWidgetLayout<QVBoxLayout>(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    auto* detailsRow = makeNestedLayout<QHBoxLayout>(rightLayout);
    detailsRow->addWidget(window.catalogUi_.cover, 0, Qt::AlignTop);
    detailsRow->addWidget(window.catalogUi_.information, 1);
    
    auto* coverButtons = makeNestedLayout<QHBoxLayout>(rightLayout);
    coverButtons->addWidget(coverBtn);
    coverButtons->addWidget(clearCoverBtn);
    coverButtons->addWidget(dataBtn);
    coverButtons->addStretch();
    
    auto* orderButtons = makeNestedLayout<QHBoxLayout>(rightLayout);
    orderButtons->addWidget(orderBtn);
    orderButtons->addWidget(reorderBtn);
    orderButtons->addStretch();
    
    rightLayout->addWidget(makeQtOwned<QLabel>(&window, "<b>Заказы по изданию</b>"));
    rightLayout->addWidget(window.catalogUi_.orders, 1);
    auto* orderBottom = makeNestedLayout<QHBoxLayout>(rightLayout);
    orderBottom->addWidget(orderStatusBtn);
    orderBottom->addStretch();
    

    auto* splitter = makeQtOwned<QSplitter>(&window, Qt::Horizontal);
    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 5);
    splitter->setStretchFactor(1, 4);
    auto* catalogTab = makeQtOwned<QWidget>(&window);
    auto* catalogLayout = makeWidgetLayout<QVBoxLayout>(catalogTab);
    catalogLayout->addWidget(splitter);
    window.tabUi_.tabs->addTab(catalogTab, "Каталог");
}

void MainWindowUiBuilder::buildShopTab(MainWindow& window) {
    window.tableUi_.shops = MainWindowUiBuilder::createView(window, window.models_.shops, PrintShopTableModel::ColAddress);
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.shops, PrintShopTableModel::ColDelete, "Удалить", [&window](int id) { MainWindowActions::deleteShop(window, id); });
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.shops, PrintShopTableModel::ColEdit, "Изменить", [&window](int id) { MainWindowActions::editShop(window, id); });
    auto* addShopBtn = makeAddButton("+ Добавить типографию", &window); addShopBtn->setObjectName("addShopBtn");
    QObject::connect(addShopBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::addShop(window); });
    window.actionUi_.editOnly << addShopBtn;
    auto* shopHint = makeQtOwned<QLabel>(&window, "Цена печати и приладка используются при расчёте сметы заявок. "
                                "Типографию, по которой есть заявки, удалить нельзя.");
    shopHint->setStyleSheet("color: #6B5B4B;");
    auto* shopTab = makeQtOwned<QWidget>(&window);
    auto* shopLayout = makeWidgetLayout<QVBoxLayout>(shopTab);
    auto* shopTop = makeNestedLayout<QHBoxLayout>(shopLayout);
    shopTop->addWidget(addShopBtn);
    shopTop->addSpacing(16);
    shopTop->addWidget(shopHint, 1);
    
    shopLayout->addWidget(window.tableUi_.shops);
    window.tabUi_.tabs->addTab(shopTab, "Типографии");
}

void MainWindowUiBuilder::buildGenreTab(MainWindow& window) {
    window.tableUi_.genres = MainWindowUiBuilder::createView(window, window.models_.genres, GenreTableModel::ColName);
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.genres, GenreTableModel::ColDelete, "Удалить", [&window](int id) { MainWindowActions::deleteGenre(window, id); });
    MainWindowUiBuilder::addRowButton(window, window.tableUi_.genres, GenreTableModel::ColEdit, "Изменить", [&window](int id) { MainWindowActions::editGenre(window, id); });
    auto* addGenreBtn = makeAddButton("+ Добавить жанр", &window); addGenreBtn->setObjectName("addGenreBtn");
    QObject::connect(addGenreBtn, &QPushButton::clicked, &window, [&window] { MainWindowActions::addGenre(window); });
    window.actionUi_.editOnly << addGenreBtn;
    auto* genreHint = makeQtOwned<QLabel>(&window, "Жанры, которые используются в изданиях, удалить нельзя. "
                                 "При переименовании жанр обновляется у всех изданий.");
    genreHint->setStyleSheet("color: #6B5B4B;");
    auto* genreTab = makeQtOwned<QWidget>(&window);
    auto* genreLayout = makeWidgetLayout<QVBoxLayout>(genreTab);
    auto* genreTop = makeNestedLayout<QHBoxLayout>(genreLayout);
    genreTop->addWidget(addGenreBtn);
    genreTop->addSpacing(16);
    genreTop->addWidget(genreHint, 1);
    
    genreLayout->addWidget(window.tableUi_.genres);
    window.tabUi_.tabs->addTab(genreTab, "Жанры");
}

void MainWindowUiBuilder::buildStatisticsTab(MainWindow& window) {
    window.tableUi_.statistics = makeQtOwned<QTextBrowser>(&window);
    window.tabUi_.tabs->addTab(window.tableUi_.statistics, "Статистика");
    QObject::connect(window.tabUi_.tabs, &QTabWidget::currentChanged, &window, [&window](int) { window.refreshStats(); });
}

void MainWindowUiBuilder::buildStaffTab(MainWindow& window) {
    auto* staffTab = makeQtOwned<QWidget>(&window); auto* staffLayout = makeWidgetLayout<QVBoxLayout>(staffTab);
    window.tableUi_.staff = makeQtOwned<QTableWidget>(&window, 0, 3);
    window.tableUi_.staff->setHorizontalHeaderLabels({"ФИО", "Логин", "Должность"});
    window.tableUi_.staff->setSelectionBehavior(QAbstractItemView::SelectRows);
    window.tableUi_.staff->setEditTriggers(QAbstractItemView::NoEditTriggers);
    window.tableUi_.staff->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    window.tableUi_.staff->setColumnWidth(0, 360);
    window.tableUi_.staff->setColumnWidth(1, 240);
    window.tableUi_.staff->setColumnWidth(2, 300);
    window.tableUi_.staff->horizontalHeader()->setStretchLastSection(true);
    auto* assignRoleBtn = makeQtOwned<QPushButton>(&window, "Назначить должность выбранному сотруднику");
    QObject::connect(assignRoleBtn, &QPushButton::clicked, &window,
                     [&window] { MainWindowUiBuilder::assignSelectedEmployeeRole(window); });
    staffLayout->addWidget(makeQtOwned<QLabel>(&window, "Новые аккаунты регистрируются без должности. Только главный администратор может назначить или изменить роль."));
    staffLayout->addWidget(window.tableUi_.staff); staffLayout->addWidget(assignRoleBtn); window.tabUi_.tabs->addTab(staffTab,"Администрирование");
}

void MainWindowUiBuilder::assignSelectedEmployeeRole(MainWindow& window) {
    const int row = window.tableUi_.staff->currentRow();
    if (row < 0 || !window.tableUi_.staff->item(row, 0)) return;
    const int employeeId = window.tableUi_.staff->item(row, 0)->data(Qt::UserRole).toInt();
    if (employeeId == window.employee_->getId()) {
        QMessageBox::warning(&window, "Назначение должности",
            "Нельзя изменить собственную роль главного администратора из этой учётной записи.");
        return;
    }
    QStringList roles;
    for (const auto& roleName : PublishingHouse::positions())
        if (roleName != "Ожидает назначения") roles << QString::fromStdString(roleName);
    bool accepted = false;
    const QString role = QInputDialog::getItem(&window, "Назначение должности",
        "Новая роль:", roles, 0, false, &accepted);
    if (!accepted) return;
    try {
        window.house_->assignEmployeePosition(employeeId, role.toStdString());
        window.storage_->saveEmployees(*window.house_);
        window.markDirty();
        window.applyPermissions();
        QMessageBox::information(&window, "Роль назначена", "Права сотрудника обновлены.");
    } catch (const PublishingException& error) {
        window.showError(error);
    }
}

void MainWindowUiBuilder::buildProposalTab(MainWindow& window) {
    auto* proposalTab = makeQtOwned<QWidget>(&window);
    auto* proposalLayout = makeWidgetLayout<QVBoxLayout>(proposalTab);
    auto* proposalInfo = makeQtOwned<QLabel>(&window,
        "Предложите произведение на рассмотрение редакции. Принимаются только файлы DOCX.");
    proposalInfo->setWordWrap(true);
    auto* proposeButton = makeAddButton("Заполнить данные и прикрепить DOCX", &window);
    QObject::connect(proposeButton, &QPushButton::clicked, &window, [&window] { MainWindowEditorial::submitWork(window); });
    proposalLayout->addWidget(proposalInfo);
    proposalLayout->addWidget(proposeButton);
    proposalLayout->addStretch();
    window.tabUi_.tabs->addTab(proposalTab, "Предложить текст");
}

void MainWindowUiBuilder::buildReviewTab(MainWindow& window) {
    auto* reviewTab = makeQtOwned<QWidget>(&window);
    auto* reviewLayout = makeWidgetLayout<QVBoxLayout>(reviewTab);
    window.tableUi_.submissions = makeQtOwned<QTableWidget>(&window, 0, 4);
    window.tableUi_.submissions->setHorizontalHeaderLabels({"ФИО автора", "Название", "Дата", "Статус"});
    window.tableUi_.submissions->setSelectionBehavior(QAbstractItemView::SelectRows);
    window.tableUi_.submissions->setEditTriggers(QAbstractItemView::NoEditTriggers);
    window.tableUi_.submissions->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    window.tableUi_.submissions->setColumnWidth(0, 280);
    window.tableUi_.submissions->setColumnWidth(1, 340);
    window.tableUi_.submissions->setColumnWidth(2, 105);
    window.tableUi_.submissions->setColumnWidth(3, 115);
    window.tableUi_.submissions->horizontalHeader()->setStretchLastSection(false);
    window.tableUi_.submissions->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(window.tabUi_.tabs, &QTabWidget::currentChanged, &window, [&window, reviewTab](int index) {
        if (window.tabUi_.tabs->widget(index) == reviewTab) {
            MainWindowEditorial::refreshSubmissionTable(window);
        }
    });
    QObject::connect(window.tableUi_.submissions, &QWidget::customContextMenuRequested,
            &window, [&window](const QPoint& position) {
                MainWindowEditorial::showSubmissionContextMenu(window, position);
            });

    auto* info = makeQtOwned<QLabel>(&window, "Для просмотра и обработки заявки нажмите по ней правой кнопкой мыши.");
    reviewLayout->addWidget(info);
    reviewLayout->addWidget(window.tableUi_.submissions);

    auto* deleteRejectedButton = makeQtOwned<QPushButton>(&window, "Удалить все отклонённые");
    deleteRejectedButton->setObjectName("deleteRejectedBtn");
    window.actionUi_.editOnly << deleteRejectedButton;
    QObject::connect(deleteRejectedButton, &QPushButton::clicked, &window, [&window] {
        MainWindowEditorial::deleteRejectedSubmissions(window);
    });
    auto* reviewBottom = makeNestedLayout<QHBoxLayout>(reviewLayout);
    reviewBottom->addWidget(deleteRejectedButton);
    reviewBottom->addStretch();
    window.tabUi_.tabs->addTab(reviewTab, "Редакторская очередь");
}

void MainWindowUiBuilder::activateNavigationGroup(MainWindow& window, const QPushButton* button) {
    for (auto* other : window.findChildren<QPushButton*>("navigationButton")) {
        other->setProperty("activeGroup", other == button);
    }
    const QStringList selected = button->property("tabNames").toStringList();
    for (int index = 0; index < window.tabUi_.tabs->count(); ++index) {
        const bool allowed = window.tabUi_.tabs->widget(index)->property("roleAllowed").toBool();
        window.tabUi_.tabs->setTabVisible(index, allowed && selected.contains(window.tabUi_.tabs->tabText(index)));
    }
    for (int index = 0; index < window.tabUi_.tabs->count(); ++index) {
        if (window.tabUi_.tabs->isTabVisible(index)) {
            window.tabUi_.tabs->setCurrentIndex(index);
            break;
        }
    }
}

QPushButton* MainWindowUiBuilder::makeNavigationButton(MainWindow& window, const QString& title,
                                                       const QStringList& names) {
    auto* button = makeQtOwned<QPushButton>(&window, title);
    button->setObjectName("navigationButton");
    button->setProperty("primary", true);
    button->setProperty("tabNames", names);
    QObject::connect(button, &QPushButton::clicked, &window,
                     [&window, button] { MainWindowUiBuilder::activateNavigationGroup(window, button); });
    return button;
}

QWidget* MainWindowUiBuilder::buildNavigation(MainWindow& window) {
    auto makeNavigationButton = [&window](const QString& title, const QStringList& names) {
        return MainWindowUiBuilder::makeNavigationButton(window, title, names);
    };

    auto* navigation = makeQtOwned<QWidget>(&window);
    auto* navigationLayout = makeWidgetLayout<QHBoxLayout>(navigation);
    navigationLayout->setContentsMargins(0, 0, 0, 8);
    navigationLayout->setSpacing(8);
    navigationLayout->addWidget(makeNavigationButton("Авторы", {"Авторы", "Издания", "Жанры", "Предложить текст"}));
    navigationLayout->addWidget(makeNavigationButton("Договоры", {"Договоры", "Мои договоры"}));
    navigationLayout->addWidget(makeNavigationButton("Производство", {"Заявки на печать", "Типографии"}));
    navigationLayout->addWidget(makeNavigationButton("Управление", {"Редакторская очередь", "Статистика", "Администрирование"}));
    navigationLayout->addWidget(makeNavigationButton("Каталог", {"Каталог"}));
    navigationLayout->addStretch();
    return navigation;
}

QString MainWindowUiBuilder::currentRoleName(const MainWindow& window) {
    return window.employee_ ? QString::fromStdString(window.employee_->getPosition()) : QString("Гость");
}

bool MainWindowUiBuilder::canEditRows(const MainWindow& window, const QTableView* view, const QString& role) {
    const bool admin = role == "Главный администратор";
    if (view == window.tableUi_.publications) return admin || role == "Редактор";
    if (view == window.tableUi_.shops) return admin || role == "Специалист по печати";
    return admin;
}

void MainWindowUiBuilder::showTableContextMenu(MainWindow& window, QTableView* view, const QPoint& position,
                                               const std::function<void(int)>& edit,
                                               const std::function<void(int)>& remove) {
    const QModelIndex index = view->indexAt(position);
    if (!index.isValid()) {
        return;
    }
    view->selectRow(index.row());
    const int id = view->model()->data(view->model()->index(index.row(), 0), Qt::UserRole).toInt();
    const QString role = currentRoleName(window);
    const bool admin = role == "Главный администратор";
    const bool canEdit = canEditRows(window, view, role);

    QMenu menu(&window);
    const QAction* openAction = menu.addAction(canEdit ? "Открыть / изменить" : "Просмотреть");
    const QAction* deleteAction = admin ? menu.addAction("Удалить") : nullptr;
    const QAction* royaltyAction = (view == window.tableUi_.contracts && admin)
                                 ? menu.addAction("Рассчитать гонорар") : nullptr;
    const QAction* selectedAction = menu.exec(view->viewport()->mapToGlobal(position));
    if (selectedAction == openAction && canEdit && edit) {
        edit(id);
    } else if (selectedAction == deleteAction && deleteAction && remove) {
        remove(id);
    } else if (selectedAction == royaltyAction && royaltyAction) {
        MainWindowActions::calculateRoyalty(window);
    }
}

void MainWindowUiBuilder::installContextMenu(MainWindow& window, QTableView* view, const std::function<void(int)>& edit, const std::function<void(int)>& remove) {
    view->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(view, &QWidget::customContextMenuRequested, &window,
                     [&window, view, edit, remove](const QPoint& position) {
                         MainWindowUiBuilder::showTableContextMenu(window, view, position, edit, remove);
                     });
}

void MainWindowUiBuilder::openPublicationText(MainWindow& window, const QModelIndex& index) {
    const int id = window.tableUi_.publications->model()->data(
        window.tableUi_.publications->model()->index(index.row(), 0), Qt::UserRole).toInt();
    MainWindowUiBuilder::openPublicationTextById(window, id);
}

void MainWindowUiBuilder::openPublicationTextById(MainWindow& window, int id) {
    QSettings settings;
    const QString path = settings.value(QString("publicationText/%1").arg(id)).toString();
    if (!path.isEmpty() && QFileInfo::exists(path)) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    } else {
        QMessageBox::information(&window, "Текст издания", "Для этого издания пока не прикреплён DOCX.");
    }
}

void MainWindowUiBuilder::showPublicationContextMenu(MainWindow& window, const QPoint& position) {
    const QModelIndex index = window.tableUi_.publications->indexAt(position);
    if (!index.isValid()) {
        return;
    }
    window.tableUi_.publications->selectRow(index.row());
    const int id = window.tableUi_.publications->model()->data(
        window.tableUi_.publications->model()->index(index.row(), 0), Qt::UserRole).toInt();
    const QString role = currentRoleName(window);
    const bool canEdit = role == "Главный администратор" || role == "Редактор";
    QMenu menu(&window);
    const QAction* openTextAction = menu.addAction("Открыть");
    const QAction* editAction = canEdit ? menu.addAction("Изменить") : nullptr;
    const QAction* selectedAction = menu.exec(window.tableUi_.publications->viewport()->mapToGlobal(position));
    if (selectedAction == openTextAction) {
        MainWindowUiBuilder::openPublicationTextById(window, id);
    } else if (selectedAction == editAction && editAction) {
        MainWindowActions::editPublication(window, id);
    }
}

void MainWindowUiBuilder::buildContextMenus(MainWindow& window) {
    MainWindowUiBuilder::installContextMenu(window, window.tableUi_.authors, [&window](int id) { MainWindowActions::editAuthor(window, id); },
                       [&window](int id) { MainWindowActions::deleteAuthor(window, id); });
    window.tableUi_.publications->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(window.tableUi_.publications, &QTableView::doubleClicked, &window,
            [&window](const QModelIndex& index) {
                MainWindowUiBuilder::openPublicationText(window, index);
            });
    QObject::connect(window.tableUi_.publications, &QWidget::customContextMenuRequested, &window,
            [&window](const QPoint& position) {
                MainWindowUiBuilder::showPublicationContextMenu(window, position);
            });
    MainWindowUiBuilder::installContextMenu(window, window.tableUi_.contracts, [&window](int id) { MainWindowActions::editContract(window, id); },
                       [&window](int id) { MainWindowActions::deleteContract(window, id); });
    MainWindowUiBuilder::installContextMenu(window, window.tableUi_.shops, [&window](int id) { MainWindowActions::editShop(window, id); },
                       [&window](int id) { MainWindowActions::deleteShop(window, id); });
    MainWindowUiBuilder::installContextMenu(window, window.tableUi_.genres, [&window](int id) { MainWindowActions::editGenre(window, id); },
                       [&window](int id) { MainWindowActions::deleteGenre(window, id); });
    MainWindowUiBuilder::installContextMenu(window, window.tableUi_.printRequests, [&window](int id) { MainWindowActions::openTracking(window, id); },
                       [&window](int id) { MainWindowActions::deletePrintRequest(window, id); });
    MainWindowUiBuilder::installContextMenu(window, window.catalogUi_.orders, [&window](int) { MainWindowCatalog::changeCatalogOrderStatus(window); },
                       [&window](int id) { MainWindowCatalog::deleteCatalogOrder(window, id); });

    window.tableUi_.authors->setColumnHidden(AuthorTableModel::ColDelete, true);
    window.tableUi_.authors->setColumnHidden(AuthorTableModel::ColEdit, true);
    window.tableUi_.publications->setColumnHidden(PublicationTableModel::ColDelete, true);
    window.tableUi_.publications->setColumnHidden(PublicationTableModel::ColEdit, true);
    window.tableUi_.contracts->setColumnHidden(window.models_.contracts->columnOf(ContractTableModel::ColDelete), true);
    window.tableUi_.contracts->setColumnHidden(window.models_.contracts->columnOf(ContractTableModel::ColEdit), true);
    window.tableUi_.shops->setColumnHidden(PrintShopTableModel::ColDelete, true);
    window.tableUi_.shops->setColumnHidden(PrintShopTableModel::ColEdit, true);
    window.tableUi_.genres->setColumnHidden(GenreTableModel::ColDelete, true);
    window.tableUi_.genres->setColumnHidden(GenreTableModel::ColEdit, true);
    window.tableUi_.printRequests->setColumnHidden(PrintRequestTableModel::ColDelete, true);
    window.tableUi_.printRequests->setColumnHidden(PrintRequestTableModel::ColEdit, true);
    window.catalogUi_.orders->setColumnHidden(CatalogOrderTableModel::ColDelete, true);
}

void MainWindowUiBuilder::buildCentralWidget(MainWindow& window, QWidget* navigation) {
    auto* header = makeQtOwned<QFrame>(&window);
    header->setObjectName("header");
    auto* headerLayout = makeWidgetLayout<QHBoxLayout>(header);
    headerLayout->setContentsMargins(24, 14, 24, 10);
    auto* brandBox = makeNestedLayout<QVBoxLayout>(headerLayout);
    auto* brand = makeQtOwned<QLabel>(&window, "Книжное издательство");
    brand->setObjectName("brand");
    auto* tagline = makeQtOwned<QLabel>(&window, "Авторы · издания · договоры · печать");
    tagline->setObjectName("tagline");
    brandBox->addWidget(brand);
    brandBox->addWidget(tagline);
    window.userUi_.user = makeQtOwned<QLabel>(&window);
    window.userUi_.user->setObjectName("userChip");
    auto* switchButton = makeQtOwned<QPushButton>(&window, "Сменить пользователя");
    QObject::connect(switchButton, &QPushButton::clicked, &window, [&window] { window.switchUser(); });
    headerLayout->addStretch();
    headerLayout->addWidget(window.userUi_.user);
    headerLayout->addWidget(switchButton);

    auto* central = makeQtOwned<QWidget>(&window);
    auto* centralLayout = makeWidgetLayout<QVBoxLayout>(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    centralLayout->addWidget(header);
    auto* body = makeNestedLayout<QVBoxLayout>(centralLayout);
    body->setContentsMargins(16, 12, 16, 8);
    body->addWidget(navigation);
    body->addWidget(window.tabUi_.tabs);
    centralLayout->setStretch(1, 1);
    window.setCentralWidget(central);
    window.statusBar()->showMessage("Готово");
}
