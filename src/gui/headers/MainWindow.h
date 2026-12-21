#pragma once
#include <QByteArray>
#include <QList>
#include <QMainWindow>
#include <QMap>
#include <functional>
#include <memory>
#include "core/headers/Employee.h"
#include "core/headers/FileStorage.h"
#include "core/headers/PublishingHouse.h"

class QAbstractItemModel;
class QAction;
class QCloseEvent;
class QModelIndex;
class QPoint;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QTabWidget;
class QTableView;
class QTextBrowser;
class QTableWidget;
class AuthorTableModel;
class PublicationTableModel;
class ContractTableModel;
class GenreTableModel;
class PrintShopTableModel;
class PrintRequestTableModel;
class CatalogOrderTableModel;
class MainWindowPermissions;
class MainWindowCatalog;
class MainWindowEditorial;
class MainWindowActions;
class MainWindowUiBuilder;
class MainWindowDataController;

struct MainWindowModels {
    AuthorTableModel* author = nullptr;
    PublicationTableModel* publication = nullptr;
    ContractTableModel* contracts = nullptr;
    ContractTableModel* myContracts = nullptr;
    GenreTableModel* genres = nullptr;
    PrintShopTableModel* shops = nullptr;
    PrintRequestTableModel* printRequests = nullptr;
    CatalogOrderTableModel* catalogOrders = nullptr;
};

struct MainWindowTabWidgets {
    QTabWidget* tabs = nullptr;
    QWidget* myTab = nullptr;
    QWidget* printTab = nullptr;
};

struct MainWindowTableWidgets {
    QTableView* authors = nullptr;
    QTableView* publications = nullptr;
    QTableView* contracts = nullptr;
    QTableView* myContracts = nullptr;
    QTableView* genres = nullptr;
    QTableView* shops = nullptr;
    QTableView* printRequests = nullptr;
    QTextBrowser* statistics = nullptr;
    QTableWidget* staff = nullptr;
    QTableWidget* submissions = nullptr;
};

struct MainWindowCatalogWidgets {
    QListWidget* list = nullptr;
    QLabel* cover = nullptr;
    QLabel* information = nullptr;
    QTableView* orders = nullptr;
    QLineEdit* search = nullptr;
    QComboBox* filter = nullptr;
    QComboBox* publicationTextChoice = nullptr;
};

struct MainWindowSearchWidgets {
    QLineEdit* authors = nullptr;
    QLineEdit* publications = nullptr;
    QLineEdit* printRequests = nullptr;
    QComboBox* genres = nullptr;
    QComboBox* publicationSort = nullptr;
    QComboBox* publicationOrder = nullptr;
    QComboBox* contractSort = nullptr;
    QComboBox* contractOrder = nullptr;
    QComboBox* printStatus = nullptr;
    QComboBox* printSort = nullptr;
    QComboBox* printOrder = nullptr;
};

struct MainWindowUserWidgets {
    QLabel* myInformation = nullptr;
    QLabel* user = nullptr;
};

struct MainWindowActionWidgets {
    QList<QWidget*> editOnly;
    QAction* save = nullptr;
    QAction* samples = nullptr;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
    friend class MainWindowPermissions;
    friend class MainWindowCatalog;
    friend class MainWindowEditorial;
    friend class MainWindowActions;
    friend class MainWindowUiBuilder;
    friend class MainWindowDataController;

    std::unique_ptr<PublishingHouse> house_ = std::make_unique<PublishingHouse>();
    std::unique_ptr<FileStorage> storage_;
    EmployeePtr employee_;
    bool dirty_ = false;
    bool loadFailed_ = false;
    MainWindowModels models_;
    MainWindowTabWidgets tabUi_;
    MainWindowTableWidgets tableUi_;
    MainWindowCatalogWidgets catalogUi_;
    MainWindowSearchWidgets searchUi_;
    MainWindowUserWidgets userUi_;
    MainWindowActionWidgets actionUi_;
    void applyPermissions();
    void updateTitle();
    void updateMyInfo();
    void refreshStats();

    void refreshAll();                                              
    void refreshGenres();                                       
    void applyFilters();                                               
    void applyPrintFilters();                                               
    void sortPublicationsFromUi();
    void sortContractsFromUi();
    void sortPrintFromUi();

    static int selectedId(const QTableView* view);                                       
    int currentContractId() const;                                                     
    void showError(const PublishingException& e);

    void markDirty();
    bool saveData();                                                         
    bool maybeSave();                                                                    
    void saveUiState() const;
    void restoreUiState();

    bool exportPdf(const QString& html, const QMap<QString, QByteArray>& images,
                   const QString& defaultName, const QString& title);
    void exportCsv(const QTableView* view, const QString& defaultName);

                                           
                                   
    void loadFromStorage();
    void loadSamples();
    void switchUser();

protected:
    void closeEvent(QCloseEvent* event) override;

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    bool login();                                                                     
    void showNotifications();                                                                   
};
