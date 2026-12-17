#pragma once
#include <QByteArray>
#include <QList>
#include <QMainWindow>
#include <QMap>
#include <functional>
#include <memory>
#include "core/Employee.h"
#include "core/FileStorage.h"
#include "core/PublishingHouse.h"

class QAbstractItemModel;
class QAction;
class QCloseEvent;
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

class MainWindow : public QMainWindow {
    Q_OBJECT
    // Порядок важен: сначала данные, потом модели, которые на них ссылаются
    std::unique_ptr<PublishingHouse> house_;
    std::unique_ptr<FileStorage> storage_;
    EmployeePtr employee_;      // вошедший сотрудник; nullptr — гость (только просмотр)
    bool dirty_ = false;        // есть несохранённые изменения
    bool loadFailed_ = false;   // при запуске файлы данных оказались повреждены

    AuthorTableModel* authorModel_;
    PublicationTableModel* publicationModel_;
    ContractTableModel* contractModel_;
    ContractTableModel* myContractModel_;
    GenreTableModel* genreModel_;
    PrintShopTableModel* shopModel_;
    PrintRequestTableModel* printModel_;
    CatalogOrderTableModel* catalogOrderModel_;

    QTabWidget* tabs_;
    QWidget* myTab_;
    QWidget* printTab_;
    QTableView* authorView_;
    QTableView* publicationView_;
    QTableView* contractView_;
    QTableView* myContractView_;
    QTableView* genreView_;
    QTableView* shopView_;
    QTableView* printView_;
    QTextBrowser* statsView_;
    QTableWidget* staffTable_ = nullptr;
    QTableWidget* submissionsTable_ = nullptr;
    QListWidget* catalogList_;          // каталог: карточки с обложками
    QLabel* catalogCoverLabel_;
    QLabel* catalogInfoLabel_;
    QTableView* catalogOrderView_;
    QLineEdit* catalogSearchEdit_;
    QComboBox* catalogFilterBox_;
    QComboBox* publicationTextChoice_ = nullptr;

    QLineEdit* authorSearchEdit_;
    QLineEdit* searchEdit_;
    QLineEdit* printSearchEdit_;
    QComboBox* genreBox_;
    QComboBox* pubSortBox_;
    QComboBox* pubOrderBox_;
    QComboBox* contractSortBox_;
    QComboBox* contractOrderBox_;
    QComboBox* printStatusBox_;
    QComboBox* printSortBox_;
    QComboBox* printOrderBox_;
    QLabel* myInfoLabel_;
    QLabel* userLabel_;

    QList<QWidget*> editOnlyWidgets_;   // элементы, недоступные гостю
    QAction* saveAct_;
    QAction* samplesAct_;

    void buildUi();
    QTableView* createView(QAbstractItemModel* model, int stretchColumn);
    void addRowButton(QTableView* view, int column, const QString& text,
                      std::function<void(int)> action);
    void applyPermissions();
    void updateTitle();
    void updateMyInfo();
    void refreshStats();

    void refreshAll();      // обновить все таблицы и сбросить поиск
    void refreshGenres();   // список жанров для фильтра изданий
    void applyFilters();    // показать издания с учётом поиска и жанра
    void applyPrintFilters();   // показать заявки с учётом поиска и статуса
    void sortPublicationsFromUi();
    void sortContractsFromUi();
    void sortPrintFromUi();

    static int selectedId(QTableView* view);   // id записи выбранной строки или -1
    int currentContractId() const;             // договор, выбранный на текущей вкладке
    void showError(const PublishingException& e);

    void markDirty();
    bool saveData();    // записать данные и состояние окна; false при ошибке
    bool maybeSave();   // спросить «Сохранить?»; false, если пользователь нажал «Отмена»
    void saveUiState();
    void restoreUiState();

    bool exportPdf(const QString& html, const QMap<QString, QByteArray>& images,
                   const QString& defaultName, const QString& title);
    void exportCsv(QTableView* view, const QString& defaultName);

    // действия (id — идентификатор записи)
    void addAuthor();
    void editAuthor(int id);
    void deleteAuthor(int id);
    void addPublication();
    void editPublication(int id);
    void deletePublication(int id);
    void signContract();
    void editContract(int id);
    void deleteContract(int id);
    void changeContractStatus();
    void calculateRoyalty();
    void saveReport();
    void saveContractPdf();
    void openSignatures();
    void addGenre();
    void editGenre(int id);
    void deleteGenre(int id);
    void addShop();
    void editShop(int id);
    void deleteShop(int id);
    void addPrintRequest(int preselectPublication = 0);
    void editPrintRequest(int id);
    void deletePrintRequest(int id);
    void openTracking(int id);
    void savePrintOrderPdf(int id);
    // каталог напечатанных изданий
    void refreshCatalog();
    void showCatalogDetails(int publicationId);
    int selectedCatalogId() const;
    void setCatalogCover();
    void clearCatalogCover();
    void editCatalogItem();
    void createCatalogOrder();
    void reorderPrint();
    void changeCatalogOrderStatus();
    void deleteCatalogOrder(int orderId);
    void loadFromStorage();
    void loadSamples();
    void switchUser();

protected:
    void closeEvent(QCloseEvent* event) override;

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    bool login();               // окно входа; false, если пользователь выбрал «Выход»
    void showNotifications();   // что требует внимания: просрочки, истекающие договоры, подписи
};
