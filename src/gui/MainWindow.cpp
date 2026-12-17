#include <utility>
#include "MainWindow.h"
#include <QAction>
#include <QCloseEvent>
#include <QBuffer>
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
#include <initializer_list>
#include <string>
#include <vector>
#include "AuthorDialog.h"
#include "SubmissionDialog.h"
#include "CatalogItemDialog.h"
#include "CatalogOrderDialog.h"
#include "CatalogOrderTableModel.h"
#include "CoverRenderer.h"
#include "AuthorTableModel.h"
#include "ButtonDelegate.h"
#include "ContractDialog.h"
#include "ContractTableModel.h"
#include "GenreDialog.h"
#include "GenreTableModel.h"
#include "InputRules.h"
#include "LoginDialog.h"
#include "PdfExporter.h"
#include "PrintRequestDialog.h"
#include "PrintRequestTableModel.h"
#include "PrintShopDialog.h"
#include "PrintShopTableModel.h"
#include "PrintTrackingDialog.h"
#include "ProgressDelegate.h"
#include "PublicationDialog.h"
#include "PublicationTableModel.h"
#include "SignatureDialog.h"
#include "core/PrintBook.h"
#include "core/Utils.h"

namespace {
const ContractStatus kStatuses[] = {ContractStatus::Draft, ContractStatus::Signed,
                                    ContractStatus::Active, ContractStatus::Expired,
                                    ContractStatus::Terminated};

struct SortItem {
    const char* title;
    int key;
};

                                                                    
void fillSortBoxes(QComboBox* keyBox, QComboBox* orderBox, std::initializer_list<SortItem> items) {
    for (const SortItem& it : items) keyBox->addItem(QString::fromUtf8(it.title), it.key);
    orderBox->addItem("По возрастанию");
    orderBox->addItem("По убыванию");
}

                                                                        
QPushButton* makeAddButton(const QString& text) {
    auto* button = new QPushButton(text);
    button->setMinimumHeight(36);
    button->setProperty("primary", true);
    return button;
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

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      house_(std::make_unique<PublishingHouse>()),
      storage_(std::make_unique<FileStorage>(
          (QCoreApplication::applicationDirPath() + "/data").toStdString())) {
    authorModel_ = new AuthorTableModel(house_->authors(), this);
    publicationModel_ = new PublicationTableModel(house_->publications(), house_->authors(), this);
    contractModel_ = new ContractTableModel(house_->contracts(), house_->employees(),
                                            ContractTableModel::All, this);
    myContractModel_ = new ContractTableModel(house_->contracts(), house_->employees(),
                                              ContractTableModel::Mine, this);
    genreModel_ = new GenreTableModel(house_->genres(), house_->publications(), this);
    shopModel_ = new PrintShopTableModel(house_->printShops(), house_->printRequests(), this);
    printModel_ = new PrintRequestTableModel(*house_, this);
    catalogOrderModel_ = new CatalogOrderTableModel(*house_, this);

    buildUi();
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
        } catch (const PublishingException&) {}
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

                                                            

QTableView* MainWindow::createView(QAbstractItemModel* model, int stretchColumn) {
    auto* view = new QTableView;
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

                                                                        
void MainWindow::addRowButton(QTableView* view, int column, const QString& text,
                              std::function<void(int)> action) {
    auto* delegate = new ButtonDelegate(text, view);
    view->setItemDelegateForColumn(column, delegate);
    connect(delegate, &ButtonDelegate::clicked, this, [this, view, action](const QModelIndex& index) {
        const int id =
            view->model()->data(view->model()->index(index.row(), 0), Qt::UserRole).toInt();
                                                                                       
        QTimer::singleShot(0, this, [action, id] { action(id); });
    });
}

void MainWindow::buildUi() {
    resize(1280, 720);

                   
    saveAct_ = new QAction("Сохранить", this);
    saveAct_->setShortcut(QKeySequence::Save);
    connect(saveAct_, &QAction::triggered, this, [this] { saveData(); });
    samplesAct_ = new QAction("Загрузить примеры данных", this);
    connect(samplesAct_, &QAction::triggered, this, [this] { loadSamples(); });
    auto* switchAct = new QAction("Сменить пользователя", this);
    connect(switchAct, &QAction::triggered, this, [this] { switchUser(); });
    auto* exitAct = new QAction("Выход", this);
    connect(exitAct, &QAction::triggered, this, &QWidget::close);
    QMenu* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction(saveAct_);
    fileMenu->addAction(samplesAct_);
    fileMenu->addSeparator();
    fileMenu->addAction(switchAct);
    fileMenu->addAction(exitAct);

    tabs_ = new QTabWidget;

                                                                                                       
    authorView_ = createView(authorModel_, AuthorTableModel::ColEmail);
    addRowButton(authorView_, AuthorTableModel::ColDelete, "Удалить", [this](int id) { deleteAuthor(id); });
    addRowButton(authorView_, AuthorTableModel::ColEdit, "Изменить", [this](int id) { editAuthor(id); });

    auto* addAuthorBtn = makeAddButton("+ Добавить автора"); addAuthorBtn->setObjectName("addAuthorBtn");
    connect(addAuthorBtn, &QPushButton::clicked, this, [this] { addAuthor(); });
    editOnlyWidgets_ << addAuthorBtn;
    authorSearchEdit_ = new QLineEdit;
    authorSearchEdit_->setPlaceholderText("Поиск по ФИО (слова можно вводить в любом порядке)…");
    authorSearchEdit_->setClearButtonEnabled(true);
    InputRules::nameField(authorSearchEdit_, 100);
    connect(authorSearchEdit_, &QLineEdit::textChanged, this, [this] {
        const QString text = authorSearchEdit_->text().trimmed();
        authorModel_->showOnly(text.isEmpty() ? house_->authors().getAll()
                                              : house_->searchAuthors(text.toStdString()));
    });

    auto* authorTab = new QWidget;
    auto* authorLayout = new QVBoxLayout(authorTab);
    auto* authorTop = new QHBoxLayout;
    authorTop->addWidget(addAuthorBtn);
    authorTop->addSpacing(16);
    authorTop->addWidget(new QLabel("Поиск:"));
    authorTop->addWidget(authorSearchEdit_, 1);
    authorLayout->addLayout(authorTop);
    authorLayout->addWidget(authorView_);
    tabs_->addTab(authorTab, "Авторы");

                                
    publicationView_ = createView(publicationModel_, PublicationTableModel::ColTitle);
    addRowButton(publicationView_, PublicationTableModel::ColDelete, "Удалить",
                 [this](int id) { deletePublication(id); });
    addRowButton(publicationView_, PublicationTableModel::ColEdit, "Изменить",
                 [this](int id) { editPublication(id); });

    auto* addPubBtn = makeAddButton("+ Добавить издание"); addPubBtn->setObjectName("addPubBtn");
    connect(addPubBtn, &QPushButton::clicked, this, [this] { addPublication(); });
    editOnlyWidgets_ << addPubBtn;
    searchEdit_ = new QLineEdit;
    searchEdit_->setPlaceholderText("Поиск по названию…");
    searchEdit_->setClearButtonEnabled(true);
    genreBox_ = new QComboBox;
    refreshGenres();
    pubSortBox_ = new QComboBox;
    pubOrderBox_ = new QComboBox;
    fillSortBoxes(pubSortBox_, pubOrderBox_,
                  {{"По номеру (ID)", static_cast<int>(PublicationSortKey::Id)},
                   {"По названию", static_cast<int>(PublicationSortKey::Title)},
                   {"По автору", static_cast<int>(PublicationSortKey::Author)},
                   {"По жанру", static_cast<int>(PublicationSortKey::Genre)},
                   {"По году издания", static_cast<int>(PublicationSortKey::Year)},
                   {"По типу издания", static_cast<int>(PublicationSortKey::Type)},
                   {"По себестоимости", static_cast<int>(PublicationSortKey::Cost)},
                   {"По сроку производства", static_cast<int>(PublicationSortKey::Days)}});
    connect(searchEdit_, &QLineEdit::textChanged, this, [this] { applyFilters(); });
    connect(genreBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { applyFilters(); });
    auto onPubSort = [this](int) {
        sortPublicationsFromUi();
        applyFilters();                                                         
    };
    connect(pubSortBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, onPubSort);
    connect(pubOrderBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, onPubSort);
    auto* pubCsvBtn = new QPushButton("Экспорт в CSV");
    connect(pubCsvBtn, &QPushButton::clicked, this, [this] { exportCsv(publicationView_, "Издания.csv"); });

    auto* pubTab = new QWidget;
    auto* pubLayout = new QVBoxLayout(pubTab);
    auto* pubTop = new QHBoxLayout;
    pubTop->addWidget(addPubBtn);
    pubTop->addSpacing(16);
    pubTop->addWidget(new QLabel("Поиск:"));
    pubTop->addWidget(searchEdit_, 1);
    pubTop->addWidget(new QLabel("Жанр:"));
    pubTop->addWidget(genreBox_);
    pubTop->addWidget(pubCsvBtn);
    pubLayout->addLayout(pubTop);
    auto* pubSortRow = new QHBoxLayout;
    pubSortRow->addWidget(new QLabel("Сортировка:"));
    pubSortRow->addWidget(pubSortBox_);
    pubSortRow->addWidget(pubOrderBox_);
    pubSortRow->addStretch();
    pubLayout->addLayout(pubSortRow);
    pubLayout->addWidget(publicationView_);
    tabs_->addTab(pubTab, "Издания");

                                 
    contractView_ = createView(contractModel_, ContractTableModel::ColPublication);
    addRowButton(contractView_, contractModel_->columnOf(ContractTableModel::ColDelete), "Удалить",
                 [this](int id) { deleteContract(id); });
    addRowButton(contractView_, contractModel_->columnOf(ContractTableModel::ColEdit), "Изменить",
                 [this](int id) { editContract(id); });

    auto* signBtn = makeAddButton("+ Заключить договор"); signBtn->setObjectName("signBtn");
    connect(signBtn, &QPushButton::clicked, this, [this] { signContract(); });
    editOnlyWidgets_ << signBtn;
    contractSortBox_ = new QComboBox;
    contractOrderBox_ = new QComboBox;
    fillSortBoxes(contractSortBox_, contractOrderBox_,
                  {{"По номеру договора", static_cast<int>(ContractSortKey::Id)},
                   {"По автору", static_cast<int>(ContractSortKey::AuthorName)},
                   {"По изданию", static_cast<int>(ContractSortKey::PublicationTitle)},
                   {"По роялти", static_cast<int>(ContractSortKey::Royalty)},
                   {"По дате подписания", static_cast<int>(ContractSortKey::SignDate)},
                   {"По сроку действия", static_cast<int>(ContractSortKey::ExpiryDate)},
                   {"По статусу", static_cast<int>(ContractSortKey::Status)}});
    auto onContractSort = [this](int) {
        sortContractsFromUi();
        contractModel_->refresh();
        myContractModel_->refresh();
    };
    connect(contractSortBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, onContractSort);
    connect(contractOrderBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, onContractSort);
    connect(contractView_, &QTableView::doubleClicked, this, [this](const QModelIndex&) {
        if (employee_ && employee_->getPosition() == "Главный администратор") editContract(selectedId(contractView_));
    });

    auto* statusBtn = new QPushButton("Изменить статус"); statusBtn->setObjectName("statusBtn");
    auto* signaturesBtn = new QPushButton("Подписи договора"); signaturesBtn->setObjectName("contractSignaturesBtn");
    auto* pdfBtn = new QPushButton("Договор в PDF"); pdfBtn->setObjectName("contractPdfBtn");
    auto* contractCsvBtn = new QPushButton("Экспорт в CSV"); contractCsvBtn->setObjectName("contractCsvBtn");
    connect(statusBtn, &QPushButton::clicked, this, [this] { changeContractStatus(); });
    connect(signaturesBtn, &QPushButton::clicked, this, [this] { openSignatures(); });
    connect(pdfBtn, &QPushButton::clicked, this, [this] { saveContractPdf(); });
    connect(contractCsvBtn, &QPushButton::clicked, this, [this] { exportCsv(contractView_, "Договоры.csv"); });
    editOnlyWidgets_ << statusBtn;

    auto* contractTab = new QWidget;
    auto* contractLayout = new QVBoxLayout(contractTab);
    auto* contractTop = new QHBoxLayout;
    contractTop->addWidget(signBtn);
    contractTop->addSpacing(16);
    contractTop->addWidget(new QLabel("Сортировка:"));
    contractTop->addWidget(contractSortBox_);
    contractTop->addWidget(contractOrderBox_);
    contractTop->addStretch();
    contractLayout->addLayout(contractTop);
    contractLayout->addWidget(contractView_);
    auto* contractBottom = new QHBoxLayout;
    contractBottom->addWidget(statusBtn);
    contractBottom->addWidget(signaturesBtn);
    contractBottom->addWidget(pdfBtn);
    contractBottom->addStretch();
    contractBottom->addWidget(contractCsvBtn);
    contractLayout->addLayout(contractBottom);
    tabs_->addTab(contractTab, "Договоры");

                                                                                 
    myContractView_ = createView(myContractModel_, ContractTableModel::ColPublication);
    myInfoLabel_ = new QLabel;
    myInfoLabel_->setWordWrap(true);
    myInfoLabel_->setStyleSheet("padding: 6px;");
    auto* mySignaturesBtn = new QPushButton("Подписи договора"); mySignaturesBtn->setObjectName("myContractSignaturesBtn");
    auto* myPdfBtn = new QPushButton("Договор в PDF"); myPdfBtn->setObjectName("myContractPdfBtn");
    connect(mySignaturesBtn, &QPushButton::clicked, this, [this] { openSignatures(); });
    connect(myPdfBtn, &QPushButton::clicked, this, [this] { saveContractPdf(); });
    myTab_ = new QWidget;
    auto* myLayout = new QVBoxLayout(myTab_);
    myLayout->addWidget(myInfoLabel_);
    myLayout->addWidget(myContractView_);
    auto* myBottom = new QHBoxLayout;
    myBottom->addWidget(mySignaturesBtn);
    myBottom->addWidget(myPdfBtn);
    myBottom->addStretch();
    myLayout->addLayout(myBottom);
    tabs_->addTab(myTab_, "Мои договоры");

                                         
    printView_ = createView(printModel_, PrintRequestTableModel::ColPublication);
    printView_->setItemDelegateForColumn(PrintRequestTableModel::ColProgress, new ProgressDelegate(printView_));
    addRowButton(printView_, PrintRequestTableModel::ColDelete, "Удалить", [this](int id) { deletePrintRequest(id); });
    addRowButton(printView_, PrintRequestTableModel::ColEdit, "Изменить", [this](int id) { editPrintRequest(id); });
    connect(printView_, &QTableView::doubleClicked, this, [this](const QModelIndex&) {
        openTracking(selectedId(printView_));
    });

    auto* addPrintBtn = makeAddButton("+ Новая заявка на печать"); addPrintBtn->setObjectName("addPrintBtn");
    connect(addPrintBtn, &QPushButton::clicked, this, [this] { addPrintRequest(); });
    editOnlyWidgets_ << addPrintBtn;
    printSearchEdit_ = new QLineEdit;
    printSearchEdit_->setPlaceholderText("Поиск по названию издания…");
    printSearchEdit_->setClearButtonEnabled(true);
    printStatusBox_ = new QComboBox;
    printStatusBox_->addItem("Все статусы", -1);
    for (int s = 0; s <= 6; ++s) printStatusBox_->addItem(QString::fromUtf8(toString(static_cast<PrintStatus>(s))), s);
    printSortBox_ = new QComboBox;
    printOrderBox_ = new QComboBox;
    fillSortBoxes(printSortBox_, printOrderBox_,
                  {{"По номеру заявки", static_cast<int>(PrintSortKey::Id)},
                   {"По изданию", static_cast<int>(PrintSortKey::Publication)},
                   {"По статусу", static_cast<int>(PrintSortKey::Status)},
                   {"По сроку готовности", static_cast<int>(PrintSortKey::Planned)},
                   {"По ходу печати", static_cast<int>(PrintSortKey::Progress)},
                   {"По смете", static_cast<int>(PrintSortKey::Estimate)},
                   {"По затратам", static_cast<int>(PrintSortKey::Spent)}});
    connect(printSearchEdit_, &QLineEdit::textChanged, this, [this] { applyPrintFilters(); });
    connect(printStatusBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { applyPrintFilters(); });
    auto onPrintSort = [this](int) {
        sortPrintFromUi();
        applyPrintFilters();
    };
    connect(printSortBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, onPrintSort);
    connect(printOrderBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, onPrintSort);

    auto* openPrintBtn = new QPushButton("Отследить заявку");
    auto* printPdfBtn = new QPushButton("Заказ-наряд в PDF");
    auto* printCsvBtn = new QPushButton("Экспорт в CSV");
    connect(openPrintBtn, &QPushButton::clicked, this, [this] { openTracking(selectedId(printView_)); });
    connect(printPdfBtn, &QPushButton::clicked, this, [this] { savePrintOrderPdf(selectedId(printView_)); });
    connect(printCsvBtn, &QPushButton::clicked, this, [this] { exportCsv(printView_, "Заявки_на_печать.csv"); });

    auto* printTab = new QWidget;
    printTab_ = printTab;
    auto* printLayout = new QVBoxLayout(printTab);
    auto* printTop = new QHBoxLayout;
    printTop->addWidget(addPrintBtn);
    printTop->addSpacing(16);
    printTop->addWidget(new QLabel("Поиск:"));
    printTop->addWidget(printSearchEdit_, 1);
    printTop->addWidget(new QLabel("Статус:"));
    printTop->addWidget(printStatusBox_);
    printLayout->addLayout(printTop);
    auto* printSortRow = new QHBoxLayout;
    printSortRow->addWidget(new QLabel("Сортировка:"));
    printSortRow->addWidget(printSortBox_);
    printSortRow->addWidget(printOrderBox_);
    printSortRow->addStretch();
    printLayout->addLayout(printSortRow);
    printLayout->addWidget(printView_);
    auto* printBottom = new QHBoxLayout;
    printBottom->addWidget(openPrintBtn);
    printBottom->addWidget(printPdfBtn);
    printBottom->addStretch();
    printBottom->addWidget(printCsvBtn);
    printLayout->addLayout(printBottom);
    tabs_->addTab(printTab, "Заявки на печать");

                                                                                 
    catalogOrderView_ = createView(catalogOrderModel_, CatalogOrderTableModel::ColCustomer);
    addRowButton(catalogOrderView_, CatalogOrderTableModel::ColDelete, "Удалить",
                 [this](int id) { deleteCatalogOrder(id); });
    catalogSearchEdit_ = new QLineEdit;
    catalogSearchEdit_->setPlaceholderText("Поиск по названию…");
    catalogSearchEdit_->setClearButtonEnabled(true);
    catalogFilterBox_ = new QComboBox;
    catalogFilterBox_->addItems({"Все издания", "В наличии", "Мало на складе", "Нет в наличии",
                                 "Ожидают выдачи из типографии"});
    connect(catalogSearchEdit_, &QLineEdit::textChanged, this, [this] { refreshCatalog(); });
    connect(catalogFilterBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { refreshCatalog(); });

    catalogList_ = new QListWidget;
    catalogList_->setViewMode(QListView::IconMode);
    catalogList_->setIconSize(QSize(128, 180));
    catalogList_->setGridSize(QSize(176, 292));
    catalogList_->setResizeMode(QListView::Adjust);
    catalogList_->setMovement(QListView::Static);
    catalogList_->setWordWrap(true);
    catalogList_->setSpacing(6);
    catalogList_->setUniformItemSizes(true);
    catalogList_->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(catalogList_, &QListWidget::itemSelectionChanged, this,
            [this] { showCatalogDetails(selectedCatalogId()); });

    catalogCoverLabel_ = new QLabel;
    catalogCoverLabel_->setFixedSize(220, 310);
    catalogCoverLabel_->setAlignment(Qt::AlignCenter);
    catalogInfoLabel_ = new QLabel;
    catalogInfoLabel_->setWordWrap(true);
    catalogInfoLabel_->setTextFormat(Qt::RichText);
    catalogInfoLabel_->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    auto* coverBtn = new QPushButton("Сменить обложку…"); coverBtn->setObjectName("coverBtn");
    auto* clearCoverBtn = new QPushButton("Убрать обложку"); clearCoverBtn->setObjectName("clearCoverBtn");
    auto* dataBtn = new QPushButton("Данные каталога…"); dataBtn->setObjectName("dataBtn");
    auto* orderBtn = makeAddButton("+ Заказать экземпляры"); orderBtn->setObjectName("orderBtn");
    auto* reorderBtn = new QPushButton("Заказать допечатку…"); reorderBtn->setObjectName("reorderBtn");
    auto* orderStatusBtn = new QPushButton("Статус заказа…"); orderStatusBtn->setObjectName("orderStatusBtn");
    connect(coverBtn, &QPushButton::clicked, this, [this] { setCatalogCover(); });
    connect(clearCoverBtn, &QPushButton::clicked, this, [this] { clearCatalogCover(); });
    connect(dataBtn, &QPushButton::clicked, this, [this] { editCatalogItem(); });
    connect(orderBtn, &QPushButton::clicked, this, [this] { createCatalogOrder(); });
    connect(reorderBtn, &QPushButton::clicked, this, [this] { reorderPrint(); });
    connect(orderStatusBtn, &QPushButton::clicked, this, [this] { changeCatalogOrderStatus(); });
    editOnlyWidgets_ << coverBtn << clearCoverBtn << dataBtn << orderBtn << reorderBtn << orderStatusBtn;

    auto* leftPanel = new QWidget;
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    auto* leftTop = new QHBoxLayout;
    leftTop->addWidget(new QLabel("Поиск:"));
    leftTop->addWidget(catalogSearchEdit_, 1);
    leftTop->addWidget(catalogFilterBox_);
    leftLayout->addLayout(leftTop);
    leftLayout->addWidget(catalogList_, 1);

    auto* rightPanel = new QWidget;
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    auto* detailsRow = new QHBoxLayout;
    detailsRow->addWidget(catalogCoverLabel_, 0, Qt::AlignTop);
    detailsRow->addWidget(catalogInfoLabel_, 1);
    rightLayout->addLayout(detailsRow);
    auto* coverButtons = new QHBoxLayout;
    coverButtons->addWidget(coverBtn);
    coverButtons->addWidget(clearCoverBtn);
    coverButtons->addWidget(dataBtn);
    coverButtons->addStretch();
    rightLayout->addLayout(coverButtons);
    auto* orderButtons = new QHBoxLayout;
    orderButtons->addWidget(orderBtn);
    orderButtons->addWidget(reorderBtn);
    orderButtons->addStretch();
    rightLayout->addLayout(orderButtons);
    rightLayout->addWidget(new QLabel("<b>Заказы по изданию</b>"));
    rightLayout->addWidget(catalogOrderView_, 1);
    auto* orderBottom = new QHBoxLayout;
    orderBottom->addWidget(orderStatusBtn);
    orderBottom->addStretch();
    rightLayout->addLayout(orderBottom);

    auto* splitter = new QSplitter(Qt::Horizontal);
    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 5);
    splitter->setStretchFactor(1, 4);
    auto* catalogTab = new QWidget;
    auto* catalogLayout = new QVBoxLayout(catalogTab);
    catalogLayout->addWidget(splitter);
    tabs_->addTab(catalogTab, "Каталог");

                                   
    shopView_ = createView(shopModel_, PrintShopTableModel::ColAddress);
    addRowButton(shopView_, PrintShopTableModel::ColDelete, "Удалить", [this](int id) { deleteShop(id); });
    addRowButton(shopView_, PrintShopTableModel::ColEdit, "Изменить", [this](int id) { editShop(id); });
    auto* addShopBtn = makeAddButton("+ Добавить типографию"); addShopBtn->setObjectName("addShopBtn");
    connect(addShopBtn, &QPushButton::clicked, this, [this] { addShop(); });
    editOnlyWidgets_ << addShopBtn;
    auto* shopHint = new QLabel("Цена печати и приладка используются при расчёте сметы заявок. "
                                "Типографию, по которой есть заявки, удалить нельзя.");
    shopHint->setStyleSheet("color: #6B5B4B;");
    auto* shopTab = new QWidget;
    auto* shopLayout = new QVBoxLayout(shopTab);
    auto* shopTop = new QHBoxLayout;
    shopTop->addWidget(addShopBtn);
    shopTop->addSpacing(16);
    shopTop->addWidget(shopHint, 1);
    shopLayout->addLayout(shopTop);
    shopLayout->addWidget(shopView_);
    tabs_->addTab(shopTab, "Типографии");

                              
    genreView_ = createView(genreModel_, GenreTableModel::ColName);
    addRowButton(genreView_, GenreTableModel::ColDelete, "Удалить", [this](int id) { deleteGenre(id); });
    addRowButton(genreView_, GenreTableModel::ColEdit, "Изменить", [this](int id) { editGenre(id); });
    auto* addGenreBtn = makeAddButton("+ Добавить жанр"); addGenreBtn->setObjectName("addGenreBtn");
    connect(addGenreBtn, &QPushButton::clicked, this, [this] { addGenre(); });
    editOnlyWidgets_ << addGenreBtn;
    auto* genreHint = new QLabel("Жанры, которые используются в изданиях, удалить нельзя. "
                                 "При переименовании жанр обновляется у всех изданий.");
    genreHint->setStyleSheet("color: #6B5B4B;");
    auto* genreTab = new QWidget;
    auto* genreLayout = new QVBoxLayout(genreTab);
    auto* genreTop = new QHBoxLayout;
    genreTop->addWidget(addGenreBtn);
    genreTop->addSpacing(16);
    genreTop->addWidget(genreHint, 1);
    genreLayout->addLayout(genreTop);
    genreLayout->addWidget(genreView_);
    tabs_->addTab(genreTab, "Жанры");

                                   
    statsView_ = new QTextBrowser;
    tabs_->addTab(statsView_, "Статистика");
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int) { refreshStats(); });

                                                               
    auto* proposalTab = new QWidget;
    auto* proposalLayout = new QVBoxLayout(proposalTab);
    auto* proposalInfo = new QLabel("Предложите произведение на рассмотрение редакции. Принимаются только файлы DOCX.");
    proposalInfo->setWordWrap(true);
    auto* proposeBtn = makeAddButton("Заполнить данные и прикрепить DOCX");
    connect(proposeBtn, &QPushButton::clicked, this, [this] {
        SubmissionDialog dialog(this);
        if (dialog.exec() != QDialog::Accepted) return;

        const QString sourcePath = dialog.filePath();
        const QString dir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                .filePath("submissions");
        if (!QDir().mkpath(dir)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось создать папку для документов.");
            return;
        }

        const QString stored = QDir(dir).filePath(
            QUuid::createUuid().toString(QUuid::WithoutBraces) + ".docx");
        if (!QFile::copy(sourcePath, stored)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось сохранить документ.");
            return;
        }

        QSettings st;
        const int n = st.beginReadArray("editorialSubmissions");
        st.endArray();
        st.beginWriteArray("editorialSubmissions");
        st.setArrayIndex(n);
        st.setValue("lastName", dialog.lastName());
        st.setValue("firstName", dialog.firstName());
        st.setValue("middleName", dialog.middleName());
        st.setValue("author", dialog.lastName() + " " + dialog.firstName() + " " + dialog.middleName());
        st.setValue("email", dialog.email());
        st.setValue("phone", dialog.phone());
        st.setValue("title", dialog.title());
        st.setValue("genre", dialog.genre());
        st.setValue("year", QDate::currentDate().year());
        st.setValue("file", stored);
        st.setValue("date", QDate::currentDate().toString(Qt::ISODate));
        st.setValue("status", "На рассмотрении");
        st.endArray();

                                                                           
        if (submissionsTable_) {
            QSettings readSettings;
            const int count = readSettings.beginReadArray("editorialSubmissions");
            submissionsTable_->setRowCount(count);
            for (int i = 0; i < count; ++i) {
                readSettings.setArrayIndex(i);
                const QString values[] = {
                    readSettings.value("author").toString(),
                    readSettings.value("title").toString(),
                    readSettings.value("date").toString(),
                    readSettings.value("status").toString()
                };
                for (int column = 0; column < 4; ++column) {
                    auto* item = new QTableWidgetItem(values[column]);
                    if (column == 0) item->setData(Qt::UserRole, i);
                    submissionsTable_->setItem(i, column, item);
                }
            }
            readSettings.endArray();
            submissionsTable_->viewport()->update();
        }
        QMessageBox::information(this, "Отправлено", "Документ передан редакции на рассмотрение.");
    });
    proposalLayout->addWidget(proposalInfo); proposalLayout->addWidget(proposeBtn); proposalLayout->addStretch();
    tabs_->addTab(proposalTab, "Предложить текст");

    auto* reviewTab = new QWidget; auto* reviewLayout = new QVBoxLayout(reviewTab);
    submissionsTable_ = new QTableWidget(0, 4);
    submissionsTable_->setHorizontalHeaderLabels({"ФИО автора", "Название", "Дата", "Статус"});
    submissionsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    submissionsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    submissionsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    submissionsTable_->setColumnWidth(0, 280);              
    submissionsTable_->setColumnWidth(1, 340);                         
    submissionsTable_->setColumnWidth(2, 105);        
    submissionsTable_->setColumnWidth(3, 115);          
    submissionsTable_->horizontalHeader()->setStretchLastSection(false);
    submissionsTable_->setContextMenuPolicy(Qt::CustomContextMenu);
    auto refreshSubmissions = [this] {
        QSettings st; const int n = st.beginReadArray("editorialSubmissions"); submissionsTable_->setRowCount(n);
        for (int i=0;i<n;++i) { st.setArrayIndex(i); const QString vals[] = {st.value("author").toString(), st.value("title").toString(), st.value("date").toString(), st.value("status").toString()};
            for (int c=0;c<4;++c) { auto* item = new QTableWidgetItem(vals[c]); if(c==0) item->setData(Qt::UserRole,i); submissionsTable_->setItem(i,c,item); } } st.endArray();
    };
    connect(tabs_, &QTabWidget::currentChanged, this, [this, reviewTab, refreshSubmissions](int index) {
        if (tabs_->widget(index) == reviewTab) refreshSubmissions();
    });
    auto selectedSubmissionPath = [this]() -> QString {
        const int r = submissionsTable_->currentRow(); if (r < 0) return {};
        QSettings st; st.beginReadArray("editorialSubmissions"); st.setArrayIndex(submissionsTable_->item(r,0)->data(Qt::UserRole).toInt());
        const QString path = st.value("file").toString(); st.endArray(); return path;
    };
    auto openSubmission = [this, selectedSubmissionPath] {
        const QString path = selectedSubmissionPath(); if (path.isEmpty() || !QFileInfo::exists(path)) { QMessageBox::warning(this,"Документ","Файл не найден."); return; }
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    };
    auto changeSubmission = [this, refreshSubmissions](bool approved) {
        const int r = submissionsTable_->currentRow(); if (r < 0) return;
        QSettings st; const int idx = submissionsTable_->item(r,0)->data(Qt::UserRole).toInt();
        const int n = st.beginReadArray("editorialSubmissions");
        struct Submission {
            QString author, lastName, firstName, middleName, email, phone, title, genre, file, date, status;
            int year = QDate::currentDate().year();
        };
        QList<Submission> rows;
        for (int i = 0; i < n; ++i) {
            st.setArrayIndex(i);
            Submission item;
            item.author = st.value("author").toString();
            item.lastName = st.value("lastName").toString();
            item.firstName = st.value("firstName").toString();
            item.middleName = st.value("middleName").toString();
            item.email = st.value("email").toString();
            item.phone = st.value("phone").toString();
            item.title = st.value("title").toString();
            item.genre = st.value("genre").toString();
            item.year = st.value("year", QDate::currentDate().year()).toInt();
            item.file = st.value("file").toString();
            item.date = st.value("date").toString();
            item.status = st.value("status").toString();
            rows.append(item);
        }
        st.endArray(); if(idx<0 || idx>=rows.size()) return;
        if (approved && rows[idx].status != "Одобрено редактором") {
            try {
                house_->addAuthor(Author(0,
                    rows[idx].lastName.toStdString(),
                    rows[idx].firstName.toStdString(),
                    rows[idx].middleName.toStdString(),
                    rows[idx].email.toStdString(),
                    rows[idx].phone.toStdString()));
                const int authorId = house_->authors().getAll().back()->getId();

                                                                                                     
                if (!house_->genreExists(rows[idx].genre.toStdString()))
                    house_->addGenre(rows[idx].genre.toStdString());

                                                                                               
                                                                                       
                house_->addPublication(std::make_shared<PrintBook>(
                    0, rows[idx].title.toStdString(), rows[idx].genre.toStdString(),
                    rows[idx].year, authorId, 0, CoverType::Soft, 0));
                const int publicationId = house_->publications().getAll().back()->getId();
                QSettings documentSettings;
                documentSettings.setValue(QString("publicationText/%1").arg(publicationId), rows[idx].file);
                markDirty();
                refreshAll();
            } catch (const PublishingException& e) { showError(e); return; }
        }
        rows[idx].status = approved ? "Одобрено редактором" : "Отклонено редактором";
        st.beginWriteArray("editorialSubmissions");
        for (int i = 0; i < rows.size(); ++i) {
            st.setArrayIndex(i);
            st.setValue("author", rows[i].author);
            st.setValue("lastName", rows[i].lastName);
            st.setValue("firstName", rows[i].firstName);
            st.setValue("middleName", rows[i].middleName);
            st.setValue("email", rows[i].email);
            st.setValue("phone", rows[i].phone);
            st.setValue("title", rows[i].title);
            st.setValue("genre", rows[i].genre);
            st.setValue("year", rows[i].year);
            st.setValue("file", rows[i].file);
            st.setValue("date", rows[i].date);
            st.setValue("status", rows[i].status);
        }
        st.endArray(); refreshSubmissions();
    };
    connect(submissionsTable_, &QWidget::customContextMenuRequested, this, [this, openSubmission, changeSubmission](const QPoint& pos) {
        const QModelIndex index = submissionsTable_->indexAt(pos); if (!index.isValid()) return;
        submissionsTable_->selectRow(index.row());
        const bool admin = employee_ && employee_->getPosition() == "Главный администратор";
        QMenu menu(this); QAction* open = menu.addAction("Открыть DOCX");
        QAction* approve = admin ? menu.addAction("Одобрить") : nullptr;
        QAction* reject = admin ? menu.addAction("Отклонить") : nullptr;
        QAction* chosen = menu.exec(submissionsTable_->viewport()->mapToGlobal(pos));
        if (chosen && chosen == open) openSubmission(); else if (chosen && approve && chosen == approve) changeSubmission(true); else if (chosen && reject && chosen == reject) changeSubmission(false);
    });
    reviewLayout->addWidget(new QLabel("Для просмотра и обработки заявки нажмите по ней правой кнопкой мыши."));
    reviewLayout->addWidget(submissionsTable_);

                                                                                           
    auto* deleteRejectedBtn = new QPushButton("Удалить все отклонённые");
    deleteRejectedBtn->setObjectName("deleteRejectedBtn");
    editOnlyWidgets_ << deleteRejectedBtn;
    connect(deleteRejectedBtn, &QPushButton::clicked, this, [this, refreshSubmissions] {
        const QString rejected = "Отклонено редактором";
        QSettings st;
        const int n = st.beginReadArray("editorialSubmissions");
        QList<QVariantMap> kept;
        QStringList removedFiles;
        int removed = 0;
        for (int i = 0; i < n; ++i) {
            st.setArrayIndex(i);
            QVariantMap row;
            for (const QString& key : st.childKeys()) row.insert(key, st.value(key));
            if (row.value("status").toString() == rejected) {
                ++removed;
                removedFiles << row.value("file").toString();
            } else {
                kept.append(row);
            }
        }
        st.endArray();
        if (removed == 0) {
            QMessageBox::information(this, "Редакторская очередь", "Отклонённых заявок в очереди нет.");
            return;
        }
        if (QMessageBox::question(this, "Удаление заявок",
                QString("Удалить все отклонённые заявки (%1 шт.) из очереди? Это действие нельзя отменить.").arg(removed)) !=
            QMessageBox::Yes)
            return;

                                                                                
                                                      
        st.beginGroup("publicationText");
        QSet<QString> usedFiles;
        for (const QString& key : st.childKeys()) usedFiles.insert(st.value(key).toString());
        st.endGroup();
        for (const QString& path : removedFiles)
            if (!path.isEmpty() && !usedFiles.contains(path)) QFile::remove(path);

        st.remove("editorialSubmissions");
        st.beginWriteArray("editorialSubmissions");
        for (int i = 0; i < kept.size(); ++i) {
            st.setArrayIndex(i);
            for (auto it = kept[i].cbegin(); it != kept[i].cend(); ++it) st.setValue(it.key(), it.value());
        }
        st.endArray();
        refreshSubmissions();
        statusBar()->showMessage(QString("Удалено отклонённых заявок: %1").arg(removed));
    });
    auto* reviewBottom = new QHBoxLayout;
    reviewBottom->addWidget(deleteRejectedBtn);
    reviewBottom->addStretch();
    reviewLayout->addLayout(reviewBottom);
    tabs_->addTab(reviewTab,"Редакторская очередь");

                                                                         
    auto* staffTab = new QWidget; auto* staffLayout = new QVBoxLayout(staffTab);
    staffTable_ = new QTableWidget(0, 3);
    staffTable_->setHorizontalHeaderLabels({"ФИО", "Логин", "Должность"});
    staffTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    staffTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    staffTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    staffTable_->setColumnWidth(0, 360);
    staffTable_->setColumnWidth(1, 240);
    staffTable_->setColumnWidth(2, 300);
    staffTable_->horizontalHeader()->setStretchLastSection(true);
    auto* assignRoleBtn = new QPushButton("Назначить должность выбранному сотруднику");
    connect(assignRoleBtn, &QPushButton::clicked, this, [this] {
        const int row = staffTable_->currentRow();
        if (row < 0 || !staffTable_->item(row, 0)) return;
        const int employeeId = staffTable_->item(row, 0)->data(Qt::UserRole).toInt();
        if (employeeId == employee_->getId()) {
            QMessageBox::warning(this, "Назначение должности",
                "Нельзя изменить собственную роль главного администратора из этой учётной записи.");
            return;
        }
        QStringList roles;
        for (const auto& roleName : PublishingHouse::positions())
            if (roleName != "Ожидает назначения") roles << QString::fromStdString(roleName);
        bool accepted = false;
        const QString role = QInputDialog::getItem(this, "Назначение должности",
            "Новая роль:", roles, 0, false, &accepted);
        if (!accepted) return;
        try {
            house_->assignEmployeePosition(employeeId, role.toStdString());
            storage_->saveEmployees(*house_);
            markDirty();
            applyPermissions();
            QMessageBox::information(this, "Роль назначена", "Права сотрудника обновлены.");
        } catch (const PublishingException& error) {
            showError(error);
        }
    });
    staffLayout->addWidget(new QLabel("Новые аккаунты регистрируются без должности. Только главный администратор может назначить или изменить роль."));
    staffLayout->addWidget(staffTable_); staffLayout->addWidget(assignRoleBtn); tabs_->addTab(staffTab,"Администрирование");

                                                                             
    auto makeNavigationButton = [this](const QString& title, const QStringList& names) {
        auto* button = new QPushButton(title);
        button->setObjectName("navigationButton");
        button->setProperty("primary", true);
        button->setProperty("tabNames", names);
        connect(button, &QPushButton::clicked, this, [this, button] {
            for (auto* other : findChildren<QPushButton*>("navigationButton"))
                other->setProperty("activeGroup", other == button);
            const QStringList selected = button->property("tabNames").toStringList();
            for (int i = 0; i < tabs_->count(); ++i) {
                const bool allowed = tabs_->widget(i)->property("roleAllowed").toBool();
                tabs_->setTabVisible(i, allowed && selected.contains(tabs_->tabText(i)));
            }
            for (int i = 0; i < tabs_->count(); ++i)
                if (tabs_->isTabVisible(i)) { tabs_->setCurrentIndex(i); break; }
        });
        return button;
    };
    auto* navigation = new QWidget;
    auto* navigationLayout = new QHBoxLayout(navigation);
    navigationLayout->setContentsMargins(0, 0, 0, 8);
    navigationLayout->setSpacing(8);
    navigationLayout->addWidget(makeNavigationButton("Авторы", {"Авторы", "Издания", "Жанры", "Предложить текст"}));
    navigationLayout->addWidget(makeNavigationButton("Договоры", {"Договоры", "Мои договоры"}));
    navigationLayout->addWidget(makeNavigationButton("Производство", {"Заявки на печать", "Типографии"}));
    navigationLayout->addWidget(makeNavigationButton("Управление", {"Редакторская очередь", "Статистика", "Администрирование"}));
    navigationLayout->addWidget(makeNavigationButton("Каталог", {"Каталог"}));
    navigationLayout->addStretch();

                                                                            
    auto installContextMenu = [this](QTableView* view, std::function<void(int)> edit, std::function<void(int)> remove) {
        view->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(view,&QWidget::customContextMenuRequested,this,[this,view,edit,remove](const QPoint& pos){ QModelIndex idx=view->indexAt(pos); if(!idx.isValid())return; view->selectRow(idx.row()); int id=view->model()->data(view->model()->index(idx.row(),0),Qt::UserRole).toInt(); QMenu menu(this); const QString role = employee_ ? QString::fromStdString(employee_->getPosition()) : QString("Гость");
            const bool admin = role == "Главный администратор";
            const bool canEditAuthor = admin; const bool canEditPublication = admin || role == "Редактор";
            const bool canEditContract = admin;
            const bool canEditShop = admin || role == "Специалист по печати";
            const bool canEdit = view == authorView_ ? canEditAuthor : view == publicationView_ ? canEditPublication : view == contractView_ ? canEditContract : view == shopView_ ? canEditShop : admin;
            QAction* open=menu.addAction(canEdit ? "Открыть / изменить" : "Просмотреть"); QAction* del=nullptr;
            if (admin) del=menu.addAction("Удалить"); QAction* royalty=nullptr; if(view==contractView_ && admin) royalty=menu.addAction("Рассчитать гонорар");
            QAction* chosen=menu.exec(view->viewport()->mapToGlobal(pos)); if(chosen && chosen==open && canEdit && edit) edit(id); else if(chosen && del && chosen==del && remove) remove(id); else if(chosen && royalty && chosen==royalty) calculateRoyalty(); });
    };
    installContextMenu(authorView_,[this](int id){editAuthor(id);},[this](int id){deleteAuthor(id);});
    publicationView_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(publicationView_, &QTableView::doubleClicked, this, [this](const QModelIndex& index) {
        const int id = publicationView_->model()->data(publicationView_->model()->index(index.row(), 0), Qt::UserRole).toInt();
        QSettings st; const QString path = st.value(QString("publicationText/%1").arg(id)).toString();
        if (!path.isEmpty() && QFileInfo::exists(path)) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
        else QMessageBox::information(this, "Текст издания", "Для этого издания пока не прикреплён DOCX.");
    });
    connect(publicationView_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        const QModelIndex index = publicationView_->indexAt(pos); if (!index.isValid()) return;
        publicationView_->selectRow(index.row()); const int id = publicationView_->model()->data(publicationView_->model()->index(index.row(),0),Qt::UserRole).toInt();
        const QString role = employee_ ? QString::fromStdString(employee_->getPosition()) : QString("Гость");
        const bool canEdit = role == "Главный администратор" || role == "Редактор";
        QMenu menu(this); QAction* openText = menu.addAction("Открыть текст издания (DOCX)");
        QAction* edit = canEdit ? menu.addAction("Изменить карточку издания") : nullptr;
        QAction* chosen = menu.exec(publicationView_->viewport()->mapToGlobal(pos));
        if (chosen && chosen == openText) { QSettings st; QString path = st.value(QString("publicationText/%1").arg(id)).toString();
            if (path.isEmpty() || !QFileInfo::exists(path)) QMessageBox::information(this,"Текст издания","Для этого издания пока не прикреплён DOCX.");
            else QDesktopServices::openUrl(QUrl::fromLocalFile(path)); }
        else if (chosen && edit && chosen == edit) editPublication(id);
    });
    installContextMenu(contractView_,[this](int id){editContract(id);},[this](int id){deleteContract(id);});
    installContextMenu(shopView_,[this](int id){editShop(id);},[this](int id){deleteShop(id);});
    installContextMenu(genreView_,[this](int id){editGenre(id);},[this](int id){deleteGenre(id);});
    installContextMenu(printView_,[this](int id){openTracking(id);},[this](int id){deletePrintRequest(id);});
    installContextMenu(catalogOrderView_,[this](int){changeCatalogOrderStatus();},[this](int id){deleteCatalogOrder(id);});
    authorView_->setColumnHidden(AuthorTableModel::ColDelete,true); authorView_->setColumnHidden(AuthorTableModel::ColEdit,true);
    publicationView_->setColumnHidden(PublicationTableModel::ColDelete,true); publicationView_->setColumnHidden(PublicationTableModel::ColEdit,true);
    contractView_->setColumnHidden(contractModel_->columnOf(ContractTableModel::ColDelete),true); contractView_->setColumnHidden(contractModel_->columnOf(ContractTableModel::ColEdit),true);
    shopView_->setColumnHidden(PrintShopTableModel::ColDelete,true); shopView_->setColumnHidden(PrintShopTableModel::ColEdit,true);
    genreView_->setColumnHidden(GenreTableModel::ColDelete,true); genreView_->setColumnHidden(GenreTableModel::ColEdit,true);
    printView_->setColumnHidden(PrintRequestTableModel::ColDelete,true); printView_->setColumnHidden(PrintRequestTableModel::ColEdit,true);
    catalogOrderView_->setColumnHidden(CatalogOrderTableModel::ColDelete,true);

                                                                  
    auto* header = new QFrame;
    header->setObjectName("header");
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(24, 14, 24, 10);
    auto* brandBox = new QVBoxLayout;
    auto* brand = new QLabel("Книжное издательство");
    brand->setObjectName("brand");
    auto* tagline = new QLabel("Авторы · издания · договоры · печать");
    tagline->setObjectName("tagline");
    brandBox->addWidget(brand);
    brandBox->addWidget(tagline);
    userLabel_ = new QLabel;
    userLabel_->setObjectName("userChip");
    auto* switchBtn = new QPushButton("Сменить пользователя");
    connect(switchBtn, &QPushButton::clicked, this, [this] { switchUser(); });
    headerLayout->addLayout(brandBox);
    headerLayout->addStretch();
    headerLayout->addWidget(userLabel_);
    headerLayout->addWidget(switchBtn);

    auto* central = new QWidget;
    auto* centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    centralLayout->addWidget(header);
    auto* body = new QVBoxLayout;
    body->setContentsMargins(16, 12, 16, 8);
    body->addWidget(navigation);
    body->addWidget(tabs_);
    centralLayout->addLayout(body, 1);
    setCentralWidget(central);
    statusBar()->showMessage("Готово");
}

void MainWindow::applyPermissions() {
    const QString role = employee_ ? QString::fromStdString(employee_->getPosition()) : QString("Гость");
    const bool admin = role == "Главный администратор";
    const bool editor = role == "Редактор";
    const bool designer = role == "Дизайнер";
    const bool manager = role == "Менеджер по договорам";
    const bool printStaff = role == "Специалист по печати";
    const bool guest = role == "Гость";
    const bool staff = !guest && !role.isEmpty();
    const bool catalogEditor = admin || designer;

                                                                                             
    for (QWidget* w : editOnlyWidgets_) w->setVisible(false);
    saveAct_->setVisible(staff); saveAct_->setEnabled(staff);
    samplesAct_->setVisible(admin); samplesAct_->setEnabled(admin);

                                                                             
    for (QWidget* w : findChildren<QWidget*>()) {
        if (w->objectName() == "catalogEditControl") w->setVisible(catalogEditor);
    }

    authorView_->setColumnHidden(AuthorTableModel::ColDelete, true); authorView_->setColumnHidden(AuthorTableModel::ColEdit, true);
    publicationView_->setColumnHidden(PublicationTableModel::ColDelete, true); publicationView_->setColumnHidden(PublicationTableModel::ColEdit, true);
    contractView_->setColumnHidden(contractModel_->columnOf(ContractTableModel::ColDelete), true); contractView_->setColumnHidden(contractModel_->columnOf(ContractTableModel::ColEdit), true);
    genreView_->setColumnHidden(GenreTableModel::ColDelete, true); genreView_->setColumnHidden(GenreTableModel::ColEdit, true);
    shopView_->setColumnHidden(PrintShopTableModel::ColDelete, true); shopView_->setColumnHidden(PrintShopTableModel::ColEdit, true);
    printView_->setColumnHidden(PrintRequestTableModel::ColDelete, true); printView_->setColumnHidden(PrintRequestTableModel::ColEdit, true);
    catalogOrderView_->setColumnHidden(CatalogOrderTableModel::ColDelete, true);

    auto hideTab = [this](const QString& name, bool visible) { for (int i=0;i<tabs_->count();++i) if (tabs_->tabText(i)==name) tabs_->setTabVisible(i,visible); };
    hideTab("Администрирование", admin);
    hideTab("Редакторская очередь", admin || editor);
    hideTab("Авторы", admin || editor || designer || manager);
    hideTab("Издания", admin || editor || designer || manager);
    hideTab("Договоры", admin || designer || manager || printStaff);
    hideTab("Мои договоры", admin || manager);
    hideTab("Заявки на печать", admin || printStaff);
    hideTab("Типографии", admin || printStaff);
    hideTab("Каталог", true);
    hideTab("Жанры", admin);
    hideTab("Статистика", !guest);
    hideTab("Предложить текст", guest);

                                                                              
    const QList<QPair<QString, bool>> visibility = {
        {"addAuthorBtn", admin}, {"addPubBtn", admin},
        {"signBtn", admin || manager}, {"statusBtn", admin},
        {"addPrintBtn", admin || printStaff}, {"addShopBtn", admin || printStaff},
        {"addGenreBtn", admin}, {"deleteRejectedBtn", admin}, {"coverBtn", catalogEditor},
        {"clearCoverBtn", catalogEditor}, {"dataBtn", catalogEditor},
        {"orderBtn", catalogEditor || guest}, {"reorderBtn", catalogEditor},
        {"orderStatusBtn", catalogEditor},
        {"contractSignaturesBtn", admin || manager}, {"contractPdfBtn", admin || manager || printStaff},
        {"contractCsvBtn", admin}, {"myContractSignaturesBtn", admin || manager},
        {"myContractPdfBtn", admin || manager}};
    for (const auto& item : visibility) if (auto* w = findChild<QWidget*>(item.first)) w->setVisible(item.second);

    for (int i=0;i<tabs_->count();++i) tabs_->widget(i)->setProperty("roleAllowed", tabs_->isTabVisible(i));
    QStringList activeNames;
    for (auto* button : findChildren<QPushButton*>("navigationButton")) {
        const QStringList names = button->property("tabNames").toStringList(); bool anyAllowed=false;
        for(int i=0;i<tabs_->count();++i) if(names.contains(tabs_->tabText(i)) && tabs_->widget(i)->property("roleAllowed").toBool()) anyAllowed=true;
        button->setVisible(anyAllowed); if(button->property("activeGroup").toBool()) activeNames=names;
    }
    if(activeNames.isEmpty()) activeNames={"Авторы","Издания","Жанры","Предложить текст"};
    for(int i=0;i<tabs_->count();++i) tabs_->setTabVisible(i,tabs_->widget(i)->property("roleAllowed").toBool() && activeNames.contains(tabs_->tabText(i)));
    bool currentVisible=false; for(int i=0;i<tabs_->count();++i) if(tabs_->widget(i)==tabs_->currentWidget()) currentVisible=tabs_->isTabVisible(i);
    if(!currentVisible) for(int i=0;i<tabs_->count();++i) if(tabs_->isTabVisible(i)){tabs_->setCurrentIndex(i);break;}

    if (staffTable_) {
        staffTable_->setRowCount(static_cast<int>(house_->employees().size()));
        int row = 0;
        for (const auto& employee : house_->employees()) {
            const QString values[] = {
                QString::fromStdString(employee->getFullName()),
                QString::fromStdString(employee->getLogin()),
                QString::fromStdString(employee->getPosition())
            };
            for (int column = 0; column < 3; ++column) {
                auto* item = new QTableWidgetItem(values[column]);
                if (column == 0) item->setData(Qt::UserRole, employee->getId());
                staffTable_->setItem(row, column, item);
            }
            ++row;
        }
    }
    if(submissionsTable_) { QSettings st; int n=st.beginReadArray("editorialSubmissions"); submissionsTable_->setRowCount(n); for(int i=0;i<n;++i){st.setArrayIndex(i); const QString vals[]={st.value("author").toString(),st.value("title").toString(),st.value("date").toString(),st.value("status").toString()}; for(int c=0;c<4;++c){auto* item=new QTableWidgetItem(vals[c]); if(c==0)item->setData(Qt::UserRole,i); submissionsTable_->setItem(i,c,item);} } st.endArray(); }
    for(auto* w:findChildren<QPushButton*>("uploadPublicationText")) { w->setVisible(admin || editor); w->setEnabled(admin || editor); }
    userLabel_->setText(staff ? QString("Сотрудник: %1 (%2)").arg(QString::fromStdString(employee_->getFullName()),role) : QString("Пользователь: %1 (Гость)").arg(employee_ ? QString::fromStdString(employee_->getFullName()) : QString("Гость")));
    updateTitle();
}

void MainWindow::updateTitle() {
    QString title = "Книжное издательство";
    title += employee_ ? " — " + QString::fromStdString(employee_->getLogin()) : QString(" — пользователь");
    if (dirty_) title += " *";
    setWindowTitle(title);
}

void MainWindow::updateMyInfo() {
    if (!employee_) {
        myInfoLabel_->clear();
        return;
    }
    const auto contracts = house_->contractsOfEmployee(employee_->getId());
    std::vector<std::string> partners;                                                        
    for (const auto& c : contracts) {
        const std::string name = c->getAuthor()->getFullName();
        if (std::find(partners.begin(), partners.end(), name) == partners.end()) partners.push_back(name);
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
    myInfoLabel_->setText(text);
}

void MainWindow::refreshStats() {
    statsView_->setHtml(QString::fromStdString(house_->buildStatisticsHtml(util::todayIso())));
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

    const int tab = settings.value("tab", 0).toInt();                                    
    if (tab >= 0 && tab < tabs_->count() && tabs_->isTabVisible(tab)) tabs_->setCurrentIndex(tab);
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
    try {
        house_->saveAll(*storage_);
    } catch (const PublishingException& e) {
        showError(e);
        return false;
    }
    dirty_ = false;
    loadFailed_ = false;
    saveUiState();
    updateTitle();
    statusBar()->showMessage("Всё сохранено в " + QString::fromStdString(storage_->dataDir()));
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
    QPushButton* cancelButton = box.addButton("Отмена", QMessageBox::RejectRole);
    box.setDefaultButton(saveButton);
    box.exec();
    if (box.clickedButton() == saveButton) return saveData();
    return box.clickedButton() != cancelButton;                                                              
}

                                                                              
void MainWindow::saveUiState() {
    QSettings settings;
    settings.setValue("geometry", saveGeometry());
    settings.setValue("tab", tabs_->currentIndex());
    settings.setValue("pubSort", pubSortBox_->currentIndex());
    settings.setValue("pubOrder", pubOrderBox_->currentIndex());
    settings.setValue("contractSort", contractSortBox_->currentIndex());
    settings.setValue("contractOrder", contractOrderBox_->currentIndex());
    settings.setValue("printSort", printSortBox_->currentIndex());
    settings.setValue("printOrder", printOrderBox_->currentIndex());
    settings.setValue("printStatus", printStatusBox_->currentIndex());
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
    restoreBox(pubSortBox_, "pubSort");
    restoreBox(pubOrderBox_, "pubOrder");
    restoreBox(contractSortBox_, "contractSort");
    restoreBox(contractOrderBox_, "contractOrder");
    restoreBox(printSortBox_, "printSort");
    restoreBox(printOrderBox_, "printOrder");
    restoreBox(printStatusBox_, "printStatus");
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (!maybeSave()) {
        event->ignore();
        return;
    }
    saveUiState();
    event->accept();
}

                                                                    

int MainWindow::selectedId(QTableView* view) {
    const QModelIndex idx = view->currentIndex();
    if (!idx.isValid()) return -1;
    return view->model()->data(view->model()->index(idx.row(), 0), Qt::UserRole).toInt();
}

int MainWindow::currentContractId() const {
    return selectedId(tabs_->currentWidget() == myTab_ ? myContractView_ : contractView_);
}

void MainWindow::showError(const PublishingException& e) {
    QMessageBox::critical(this, "Ошибка", QString::fromStdString(e.what()));
}

void MainWindow::refreshGenres() {
    const bool wasBlocked = genreBox_->blockSignals(true);
    genreBox_->clear();
    genreBox_->addItem("Все жанры");
    std::vector<std::string> genres;
    for (const auto& p : house_->publications())
        if (std::find(genres.begin(), genres.end(), p->getGenre()) == genres.end())
            genres.push_back(p->getGenre());
    std::sort(genres.begin(), genres.end());
    for (const auto& g : genres) genreBox_->addItem(QString::fromStdString(g));
    genreBox_->blockSignals(wasBlocked);
}

void MainWindow::refreshAll() {
    if (publicationTextChoice_) {
        const int previous = publicationTextChoice_->currentData().toInt();
        publicationTextChoice_->clear();
        for (const auto& pub : house_->publications())
            publicationTextChoice_->addItem(QString::fromStdString(pub->getTitle()), pub->getId());
        const int index = publicationTextChoice_->findData(previous);
        if (index >= 0) publicationTextChoice_->setCurrentIndex(index);
    }
                                                                                             
    for (QLineEdit* edit : {authorSearchEdit_, searchEdit_, printSearchEdit_}) {
        const bool wasBlocked = edit->blockSignals(true);
        edit->clear();
        edit->blockSignals(wasBlocked);
    }
    refreshGenres();
    sortPublicationsFromUi();
    sortContractsFromUi();
    sortPrintFromUi();
    authorModel_->refresh();
    publicationModel_->refresh();
    contractModel_->refresh();
    myContractModel_->setEmployeeId(employee_ ? employee_->getId() : 0);
    genreModel_->refresh();
    shopModel_->refresh();
    applyPrintFilters();
    refreshCatalog();
    updateMyInfo();
    refreshStats();
}

void MainWindow::sortPublicationsFromUi() {
    house_->sortPublications(static_cast<PublicationSortKey>(pubSortBox_->currentData().toInt()),
                             pubOrderBox_->currentIndex() == 0);
}

void MainWindow::sortContractsFromUi() {
    house_->sortContracts(static_cast<ContractSortKey>(contractSortBox_->currentData().toInt()),
                          contractOrderBox_->currentIndex() == 0);
}

void MainWindow::sortPrintFromUi() {
    house_->sortPrintRequests(static_cast<PrintSortKey>(printSortBox_->currentData().toInt()),
                              printOrderBox_->currentIndex() == 0);
}

                                                      
void MainWindow::applyFilters() {
    const QString text = searchEdit_->text().trimmed();
    const bool byGenre = genreBox_->currentIndex() > 0;
    const std::string genre = genreBox_->currentText().toStdString();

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
    publicationModel_->showOnly(list);
}

                                                        
void MainWindow::applyPrintFilters() {
    const std::string needle = util::toLowerUtf8(printSearchEdit_->text().trimmed().toStdString());
    const int status = printStatusBox_->currentData().toInt();
    std::vector<PrintRequestPtr> list;
    for (const auto& r : house_->printRequests()) {
        if (status >= 0 && static_cast<int>(r->getStatus()) != status) continue;
        if (!needle.empty()) {
            const std::string title =
                util::toLowerUtf8(house_->publications().findById(r->getPublicationId())->getTitle());
            if (title.find(needle) == std::string::npos) continue;
        }
        list.push_back(r);
    }
    printModel_->showOnly(list);
}

                                                            

bool MainWindow::exportPdf(const QString& html, const QMap<QString, QByteArray>& images,
                           const QString& defaultName, const QString& title) {
    const QString defaultPath =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultName;
    QString path = QFileDialog::getSaveFileName(this, "Сохранить PDF", defaultPath, "Документы PDF (*.pdf)");
    if (path.isEmpty()) return false;
    if (!path.endsWith(".pdf", Qt::CaseInsensitive)) path += ".pdf";

    QString error;
    if (!PdfExporter::exportHtml(html, images, path, title, &error)) {
        QMessageBox::critical(this, "Ошибка", error);
        return false;
    }
    statusBar()->showMessage("PDF сохранён: " + path);
    if (QMessageBox::question(this, "PDF создан", "Файл сохранён:\n" + path + "\n\nОткрыть его?") ==
        QMessageBox::Yes)
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    return true;
}

                                                                               
void MainWindow::exportCsv(QTableView* view, const QString& defaultName) {
    QAbstractItemModel* model = view->model();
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
        QMessageBox::critical(this, "Ошибка", "Не удалось создать файл: " + path);
        return;
    }
    file.write("\xEF\xBB\xBF");
    file.write(text.toUtf8());
    file.close();
    statusBar()->showMessage(QString("Таблица сохранена: %1 (строк: %2)").arg(path).arg(model->rowCount()));
}

                                                         

void MainWindow::addAuthor() {
    AuthorDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        house_->addAuthor(dialog.getAuthor());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Автор добавлен");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::editAuthor(int id) {
    try {
        const AuthorPtr author = house_->authors().findById(id);
        AuthorDialog dialog(this, author.get());
        if (dialog.exec() != QDialog::Accepted) return;
        house_->updateAuthor(id, dialog.getAuthor());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Данные автора изменены");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::deleteAuthor(int id) {
    try {
        const AuthorPtr author = house_->authors().findById(id);
        const auto [pubs, contracts] = house_->authorDependencies(id);
        QString text = "Удалить автора «" + QString::fromStdString(author->getFullName()) + "»?";
        if (pubs > 0 || contracts > 0)
            text += QString("\n\nВместе с ним будут удалены его издания (%1), договоры (%2) и заявки на печать этих изданий.")
                        .arg(pubs).arg(contracts);
        if (QMessageBox::question(this, "Удаление автора", text) != QMessageBox::Yes) return;
        house_->removeAuthor(id);
        markDirty();
        refreshAll();
        statusBar()->showMessage("Автор удалён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                          

void MainWindow::addPublication() {
    if (house_->authors().size() == 0) {
        QMessageBox::information(this, "Нет авторов", "Сначала добавьте хотя бы одного автора.");
        return;
    }
    if (house_->genres().size() == 0) {
        QMessageBox::information(this, "Нет жанров", "Сначала добавьте жанр на вкладке «Жанры».");
        return;
    }
    PublicationDialog dialog(house_->authors(), house_->genres(), this);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        house_->addPublication(dialog.getPublication());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Издание добавлено");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::editPublication(int id) {
    try {
        const PublicationPtr pub = house_->findPublication(id);
        PublicationDialog dialog(house_->authors(), house_->genres(), this, pub.get());
        if (dialog.exec() != QDialog::Accepted) return;
        const std::string note = house_->updatePublication(id, dialog.getPublication());
        markDirty();
        refreshAll();
        statusBar()->showMessage(QString("Данные издания изменены. ") + QString::fromStdString(note));
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::deletePublication(int id) {
    try {
        const PublicationPtr pub = house_->findPublication(id);
        if (QMessageBox::question(this, "Удаление издания",
                                  "Удалить издание «" + QString::fromStdString(pub->getTitle()) +
                                      "» вместе с договорами и заявками на печать?") != QMessageBox::Yes)
            return;
        house_->removePublication(id);
        markDirty();
        refreshAll();
        statusBar()->showMessage("Издание удалено");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                           

void MainWindow::signContract() {
    if (!employee_) return;
    if (house_->publications().size() == 0) {
        QMessageBox::information(this, "Нет изданий", "Сначала добавьте издание.");
        return;
    }
    ContractDialog dialog(house_->authors(), house_->publications(), this);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        house_->signContract(dialog.authorId(), dialog.publicationId(), dialog.royaltyPercent(),
                             dialog.signDate(), dialog.expiryDate(), employee_->getId());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Договор заключён и добавлен на вкладку «Мои договоры»");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::editContract(int id) {
    if (id < 0) {
        QMessageBox::information(this, "Изменение", "Выберите договор в таблице.");
        return;
    }
    try {
        const ContractPtr contract = house_->contracts().findById(id);
        ContractDialog dialog(house_->authors(), house_->publications(), this, contract.get());
        if (dialog.exec() != QDialog::Accepted) return;
        house_->updateContract(id, dialog.authorId(), dialog.publicationId(), dialog.royaltyPercent(),
                               dialog.signDate(), dialog.expiryDate());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Условия договора изменены");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::deleteContract(int id) {
    if (QMessageBox::question(this, "Удаление договора",
                              "Удалить договор №" + QString::number(id) + "?") != QMessageBox::Yes)
        return;
    try {
        house_->removeContract(id);
        markDirty();
        refreshAll();
        statusBar()->showMessage("Договор удалён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::changeContractStatus() {
    const int id = currentContractId();
    if (id < 0) {
        QMessageBox::information(this, "Статус", "Выберите договор в таблице.");
        return;
    }
    QStringList items;
    for (ContractStatus s : kStatuses) items << QString::fromUtf8(toString(s));
    bool ok = false;
    const QString chosen = QInputDialog::getItem(this, "Статус договора", "Новый статус:", items, 0,
                                                 false, &ok);
    if (!ok) return;
    try {
        house_->changeContractStatus(id, kStatuses[items.indexOf(chosen)]);
        markDirty();
        contractModel_->refresh();
        myContractModel_->refresh();
        statusBar()->showMessage("Статус изменён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::calculateRoyalty() {
    const int id = currentContractId();
    if (id < 0) {
        QMessageBox::information(this, "Гонорар", "Выберите договор в таблице.");
        return;
    }
    bool ok = false;
    const double revenue = QInputDialog::getDouble(this, "Расчёт гонорара",
                                                   "Выручка от продаж (BYN):", 1000.0, 0.0, 1e9, 2, &ok);
    if (!ok) return;
    try {
        const double royalty = house_->calculateRoyalty(id, revenue);
        QMessageBox::information(this, "Гонорар автора",
                                 "Гонорар по договору №" + QString::number(id) + ": " +
                                     QString::number(royalty, 'f', 2) + " BYN");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                                               
void MainWindow::saveReport() {
    const int id = currentContractId();
    if (id < 0) {
        QMessageBox::information(this, "Отчёт", "Выберите договор в таблице.");
        return;
    }
    try {
        const std::string preparedBy =
            employee_ ? employee_->getFullName() + " (" + employee_->getPosition() + ")"
                      : std::string("гость (режим просмотра)");
        const std::string report = house_->buildContractReport(id, util::todayIso(), preparedBy);

        const QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) +
                                    QString("/Договор_%1_отчёт.txt").arg(id);
        const QString path = QFileDialog::getSaveFileName(this, "Сохранить отчёт по договору",
                                                          defaultPath, "Текстовые файлы (*.txt)");
        if (path.isEmpty()) return;

        QByteArray data = QByteArray::fromStdString(report);
        data.replace("\n", "\r\n");                                                   
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            throw PublishingException("Не удалось создать файл: " + path.toStdString());
        file.write("\xEF\xBB\xBF");                                            
        file.write(data);
        file.close();
        statusBar()->showMessage("Отчёт сохранён: " + path);
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                                 
void MainWindow::saveContractPdf() {
    const int id = currentContractId();
    if (id < 0) {
        QMessageBox::information(this, "Договор в PDF", "Выберите договор в таблице.");
        return;
    }
    try {
        const ContractPtr contract = house_->contracts().findById(id);
        const std::string preparedBy =
            employee_ ? employee_->getFullName() + ", " + employee_->getPosition() : std::string("гость");
        const QString html = QString::fromStdString(house_->buildContractHtml(id, util::todayIso(), preparedBy));

        QMap<QString, QByteArray> images;                                                
        if (contract->hasAuthorSignature())
            images["sig_author"] = QByteArray::fromStdString(contract->getAuthorSignature());
        if (contract->hasEmployeeSignature())
            images["sig_employee"] = QByteArray::fromStdString(contract->getEmployeeSignature());

        exportPdf(html, images, QString("Договор_%1.pdf").arg(id), QString("Авторский договор №%1").arg(id));
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                                                 
void MainWindow::openSignatures() {
    const int id = currentContractId();
    if (id < 0) {
        QMessageBox::information(this, "Подписи", "Выберите договор в таблице.");
        return;
    }
    try {
        const ContractPtr contract = house_->contracts().findById(id);
        QString employeeName = "сотрудник издательства";
        if (contract->getEmployeeId() != 0)
            employeeName = QString::fromStdString(
                house_->employees().findById(contract->getEmployeeId())->getFullName());
        else if (employee_)
            employeeName = QString::fromStdString(employee_->getFullName());

        const QString title = QString("Договор №%1: «%2»")
                                  .arg(id)
                                  .arg(QString::fromStdString(contract->getPublication()->getTitle()));
        SignatureDialog dialog(title, QString::fromStdString(contract->getAuthor()->getFullName()),
                               employeeName, contract->getAuthorSignature(),
                               contract->getEmployeeSignature(), employee_ == nullptr, this);
        if (dialog.exec() != QDialog::Accepted || !employee_) return;
        house_->setContractSignatures(id, dialog.authorPng(), dialog.employeePng());
        markDirty();
        contractModel_->refresh();
        myContractModel_->refresh();
        statusBar()->showMessage("Подписи сохранены в договоре №" + QString::number(id));
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                        

void MainWindow::addGenre() {
    GenreDialog dialog("Новый жанр", QString(), this);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        house_->addGenre(dialog.name());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Жанр добавлен");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::editGenre(int id) {
    try {
        const GenrePtr genre = house_->genres().findById(id);
        GenreDialog dialog("Изменение жанра", QString::fromStdString(genre->getName()), this);
        if (dialog.exec() != QDialog::Accepted) return;
        house_->renameGenre(id, dialog.name());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Жанр изменён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::deleteGenre(int id) {
    try {
        const GenrePtr genre = house_->genres().findById(id);
        if (QMessageBox::question(this, "Удаление жанра",
                                  "Удалить жанр «" + QString::fromStdString(genre->getName()) + "»?") !=
            QMessageBox::Yes)
            return;
        house_->removeGenre(id);
        markDirty();
        refreshAll();
        statusBar()->showMessage("Жанр удалён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                             

void MainWindow::addShop() {
    PrintShopDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        house_->addPrintShop(dialog.name(), dialog.city(), dialog.address(), dialog.pricePerPage(), dialog.setupFee());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Типография добавлена");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::editShop(int id) {
    try {
        const PrintShopPtr shop = house_->printShops().findById(id);
        PrintShopDialog dialog(this, shop.get());
        if (dialog.exec() != QDialog::Accepted) return;
        house_->updatePrintShop(id, dialog.name(), dialog.city(), dialog.address(), dialog.pricePerPage(),
                                dialog.setupFee());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Данные типографии изменены (сметы заявок пересчитаны)");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::deleteShop(int id) {
    try {
        const PrintShopPtr shop = house_->printShops().findById(id);
        if (QMessageBox::question(this, "Удаление типографии",
                                  "Удалить типографию «" + QString::fromStdString(shop->getName()) + "»?") !=
            QMessageBox::Yes)
            return;
        house_->removePrintShop(id);
        markDirty();
        refreshAll();
        statusBar()->showMessage("Типография удалена");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                                   

void MainWindow::addPrintRequest(int preselectPublication) {
    if (!employee_) return;
    bool hasPrintBook = false;
    for (const auto& p : house_->publications())
        if (dynamic_cast<const PrintBook*>(p.get())) hasPrintBook = true;
    if (!hasPrintBook) {
        QMessageBox::information(this, "Нет изданий для печати",
                                 "Для заявки нужна печатная книга. Добавьте её на вкладке «Издания».");
        return;
    }
    if (house_->printShops().size() == 0) {
        QMessageBox::information(this, "Нет типографий", "Сначала добавьте типографию на вкладке «Типографии».");
        return;
    }
    PrintRequestDialog dialog(*house_, this);
    if (preselectPublication > 0) dialog.selectPublication(preselectPublication);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        house_->createPrintRequest(dialog.publicationId(), dialog.shopId(), dialog.copies(), dialog.binding(),
                                   dialog.priority(), dialog.extraCosts(), dialog.note(), employee_->getId(),
                                   util::todayIso());
        markDirty();
        refreshAll();
        statusBar()->showMessage("Заявка на печать создана");
        if (preselectPublication > 0) tabs_->setCurrentWidget(printTab_);                                   
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::editPrintRequest(int id) {
    if (id < 0) {
        QMessageBox::information(this, "Изменение", "Выберите заявку в таблице.");
        return;
    }
    try {
        const PrintRequestPtr request = house_->printRequests().findById(id);
        PrintRequestDialog dialog(*house_, this, request.get());
        if (dialog.exec() != QDialog::Accepted) return;
        const std::string description = house_->editPrintRequest(id, dialog.data(), employee_ ? employee_->getId() : 0,
                                                                 util::todayIso());
        if (description.empty()) {
            statusBar()->showMessage("Изменений нет");
            return;
        }
        markDirty();
        refreshAll();
        statusBar()->showMessage("Заявка изменена: " + QString::fromStdString(description));
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::deletePrintRequest(int id) {
    if (QMessageBox::question(this, "Удаление заявки",
                              "Удалить заявку на печать №" + QString::number(id) + "?") != QMessageBox::Yes)
        return;
    try {
        house_->removePrintRequest(id);
        markDirty();
        refreshAll();
        statusBar()->showMessage("Заявка удалена");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                                         
void MainWindow::openTracking(int id) {
    if (id < 0) {
        QMessageBox::information(this, "Заявка", "Выберите заявку в таблице.");
        return;
    }
    PrintTrackingDialog dialog(*house_, id, employee_ ? employee_->getId() : 0, employee_ != nullptr, this);
    connect(&dialog, &PrintTrackingDialog::changed, this, [this] { markDirty(); });
    connect(&dialog, &PrintTrackingDialog::exportRequested, this, [this](int requestId) {
        savePrintOrderPdf(requestId);
    });
    dialog.exec();
    refreshAll();
}

void MainWindow::savePrintOrderPdf(int id) {
    if (id < 0) {
        QMessageBox::information(this, "Заказ-наряд", "Выберите заявку в таблице.");
        return;
    }
    try {
        const std::string preparedBy =
            employee_ ? employee_->getFullName() + ", " + employee_->getPosition() : std::string("гость");
        const QString html =
            QString::fromStdString(house_->buildPrintOrderHtml(id, util::todayIso(), preparedBy));
        exportPdf(html, {}, QString("Заказ-наряд_%1.pdf").arg(id), QString("Заказ-наряд на печать №%1").arg(id));
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                           

void MainWindow::loadFromStorage() {
    if (!maybeSave()) return;
    try {
        house_->loadAll(*storage_);
    } catch (const PublishingException& e) {
        showError(e);
        return;
    }
    dirty_ = false;
    loadFailed_ = false;
    refreshAll();
    updateTitle();
    statusBar()->showMessage("Данные загружены из " + QString::fromStdString(storage_->dataDir()));
}

void MainWindow::loadSamples() {
    if (QMessageBox::question(this, "Примеры данных",
                              "Текущие данные будут заменены примерами. Продолжить?") != QMessageBox::Yes)
        return;
    house_->loadSampleData();
    markDirty();
    refreshAll();
    statusBar()->showMessage("Загружены примеры данных");
}

                                                          

int MainWindow::selectedCatalogId() const {
    const auto items = catalogList_->selectedItems();
    return items.isEmpty() ? -1 : items.first()->data(Qt::UserRole).toInt();
}

                                                                 
void MainWindow::refreshCatalog() {
    const int keep = selectedCatalogId();
    const std::string needle = util::toLowerUtf8(catalogSearchEdit_->text().trimmed().toStdString());
    const int filter = catalogFilterBox_->currentIndex();

    const bool wasBlocked = catalogList_->blockSignals(true);
    catalogList_->clear();
    QListWidgetItem* toSelect = nullptr;
    for (int pid : house_->catalogPublicationIds()) {
        const PublicationPtr pub = house_->findPublication(pid);
        const StockInfo info = house_->stockInfo(pid);
        const CatalogItem item = house_->catalogItem(pid);
        if (!needle.empty() && util::toLowerUtf8(pub->getTitle()).find(needle) == std::string::npos) continue;
        const bool low = info.received > 0 && info.available() < item.getMinStock();
        if (filter == 1 && info.available() <= 0) continue;
        if (filter == 2 && !low) continue;
        if (filter == 3 && info.available() > 0) continue;
        if (filter == 4 && info.inTransit <= 0) continue;

        const QString title = QString::fromStdString(pub->getTitle());
        const QString author = QString::fromStdString(house_->authors().findById(pub->getAuthorId())->getFullName());
        QString stock;
        if (info.received == 0 && info.inTransit > 0) stock = QString("Ожидает выдачи: %1 экз.").arg(info.inTransit);
        else if (info.available() <= 0) stock = "Нет в наличии";
        else stock = QString("В наличии: %1 экз.").arg(info.available()) + (low ? " (мало)" : "");

        auto* entry = new QListWidgetItem(QIcon(CoverRenderer::render(title, author, item.getCover(), QSize(128, 180))),
                                          title + "\n" + stock);
        entry->setData(Qt::UserRole, pid);
        entry->setToolTip(QString("%1\n%2\nЦена: %3 BYN").arg(title, author, QString::number(item.getPrice(), 'f', 2)));
        catalogList_->addItem(entry);
        if (pid == keep) toSelect = entry;
    }
    if (!toSelect && catalogList_->count() > 0) toSelect = catalogList_->item(0);
    if (toSelect) toSelect->setSelected(true);
    catalogList_->blockSignals(wasBlocked);
    showCatalogDetails(selectedCatalogId());
}

void MainWindow::showCatalogDetails(int id) {
    if (id < 0) {
        catalogCoverLabel_->setPixmap(QPixmap());
        catalogCoverLabel_->setText("Выберите издание\nв каталоге");
        catalogInfoLabel_->setText(
            "Каталог пополняется, когда заявка на печать получает статус «Готова к выдаче» или «Выдана». "
            "Экземпляры поступают на склад, когда заявка выдана, а заказы покупателей уменьшают остаток.");
        catalogOrderModel_->setPublicationId(0);
        return;
    }
    try {
        const PublicationPtr pub = house_->findPublication(id);
        const CatalogItem item = house_->catalogItem(id);
        const StockInfo info = house_->stockInfo(id);
        const QString title = QString::fromStdString(pub->getTitle());
        const QString author = QString::fromStdString(house_->authors().findById(pub->getAuthorId())->getFullName());
        catalogCoverLabel_->setPixmap(CoverRenderer::render(title, author, item.getCover(), QSize(220, 310)));

        const long long available = info.available();
        const bool low = info.received > 0 && available < item.getMinStock();
        const QString color = available < 0 ? "#B01E1E" : (low ? "#8A5A00" : "#2E6B34");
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
        catalogInfoLabel_->setText(html);
        catalogOrderModel_->setPublicationId(id);
    } catch (const PublishingException& e) {
        catalogInfoLabel_->setText(QString::fromStdString(e.what()));
    }
}

                                                                                
void MainWindow::setCatalogCover() {
    const int id = selectedCatalogId();
    if (id < 0) {
        QMessageBox::information(this, "Обложка", "Выберите издание в каталоге.");
        return;
    }
    const QString path = QFileDialog::getOpenFileName(
        this, "Выберите изображение обложки", QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        "Изображения (*.png *.jpg *.jpeg *.bmp *.gif *.webp)");
    if (path.isEmpty()) return;
    QImage image(path);
    if (image.isNull()) {
        QMessageBox::warning(this, "Обложка", "Не удалось открыть изображение. Выберите файл PNG или JPG.");
        return;
    }
    if (image.width() > 600 || image.height() > 840)
        image = image.scaled(600, 840, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    try {
        house_->setCatalogCover(id, std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())));
        markDirty();
        refreshCatalog();
        statusBar()->showMessage("Обложка установлена");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::clearCatalogCover() {
    const int id = selectedCatalogId();
    if (id < 0) {
        QMessageBox::information(this, "Обложка", "Выберите издание в каталоге.");
        return;
    }
    try {
        house_->setCatalogCover(id, std::string());
        markDirty();
        refreshCatalog();
        statusBar()->showMessage("Обложка убрана, показывается заставка");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::editCatalogItem() {
    const int id = selectedCatalogId();
    if (id < 0) {
        QMessageBox::information(this, "Каталог", "Выберите издание в каталоге.");
        return;
    }
    try {
        const QString title = QString::fromStdString(house_->findPublication(id)->getTitle());
        CatalogItemDialog dialog(title, house_->catalogItem(id), this);
        if (dialog.exec() != QDialog::Accepted) return;
        house_->updateCatalogItem(id, dialog.price(), dialog.minStock(), dialog.annotation());
        markDirty();
        refreshCatalog();
        statusBar()->showMessage("Данные каталога сохранены");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::createCatalogOrder() {
    const int id = selectedCatalogId();
    if (id < 0 || !employee_) {
        QMessageBox::information(this, "Заказ", "Выберите издание в каталоге.");
        return;
    }
    try {
        const bool guest = employee_->getPosition() == "Гость";
        const StockInfo info = house_->stockInfo(id);
        if (info.available() <= 0) {
            QMessageBox::information(this, "Нет в наличии",
                                     guest ? "Свободных экземпляров этого издания сейчас нет. Загляните в каталог позже."
                                           : "Свободных экземпляров нет. Закажите допечатку или дождитесь выдачи тиража из типографии.");
            return;
        }
        const QString title = QString::fromStdString(house_->findPublication(id)->getTitle());
        CatalogOrderDialog dialog(title, info.available(), house_->catalogItem(id).getPrice(), this);
        if (guest) dialog.setCustomer(QString::fromStdString(employee_->getFullName()));                              
        if (dialog.exec() != QDialog::Accepted) return;
        house_->createOrder(id, dialog.customer(), dialog.quantity(), employee_->getId(), util::todayIso());
        markDirty();
        refreshAll();
                                                                                
        if (guest && !saveData()) return;
        statusBar()->showMessage("Заказ оформлен, экземпляры зарезервированы");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

                                                                        
void MainWindow::reorderPrint() {
    const int id = selectedCatalogId();
    if (id < 0) {
        QMessageBox::information(this, "Допечатка", "Выберите издание в каталоге.");
        return;
    }
    addPrintRequest(id);
}

void MainWindow::changeCatalogOrderStatus() {
    const int id = selectedId(catalogOrderView_);
    if (id < 0) {
        QMessageBox::information(this, "Статус заказа", "Выберите заказ в таблице.");
        return;
    }
    try {
        const CatalogOrderPtr order = house_->catalogOrders().findById(id);
        const auto next = allowedNext(order->getStatus());
        if (next.empty()) {
            QMessageBox::information(this, "Статус заказа", "Заказ завершён, статус больше не меняется.");
            return;
        }
        QStringList items;
        for (OrderStatus st : next) items << QString::fromUtf8(toString(st));
        bool ok = false;
        const QString chosen = QInputDialog::getItem(this, "Статус заказа", "Новый статус:", items, 0, false, &ok);
        if (!ok) return;
        house_->changeOrderStatus(id, next[items.indexOf(chosen)]);
        markDirty();
        refreshAll();
        statusBar()->showMessage("Статус заказа изменён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::deleteCatalogOrder(int orderId) {
    if (QMessageBox::question(this, "Удаление заказа",
                              "Удалить заказ №" + QString::number(orderId) + "? Экземпляры вернутся в «доступно».") !=
        QMessageBox::Yes)
        return;
    try {
        house_->removeOrder(orderId);
        markDirty();
        refreshAll();
        statusBar()->showMessage("Заказ удалён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}
