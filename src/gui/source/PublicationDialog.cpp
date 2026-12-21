#include <utility>
#include "gui/headers/QtOwnership.h"
#include <memory>
#include "gui/headers/PublicationDialog.h"
#include <QComboBox>
#include <QDate>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSettings>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>
#include <QStringList>
#include <QVBoxLayout>
#include <initializer_list>
#include "core/headers/EBook.h"
#include "core/headers/PrintBook.h"
#include "core/headers/Utils.h"
#include "gui/headers/InputRules.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/InvalidInputException.h"

PublicationDialog::PublicationDialog(const Repository<Author>& authors,
                                     const Repository<Genre>& genres, QWidget* parent,
                                     const Publication* existing)
    : QDialog(parent), typeBox_(makeQtOwned<QComboBox>(this)),
      titleEdit_(makeQtOwned<QLineEdit>(this)), genreBox_(makeQtOwned<QComboBox>(this)),
      docxEdit_(makeQtOwned<QLineEdit>(this)) {
    setWindowTitle("Новое издание");


    typeBox_->addItems({"Печатная книга", "Электронная книга"});
    QStringList genreNames;
    for (const auto& g : genres) genreNames << QString::fromStdString(g->getName());
    genreNames.sort(Qt::CaseInsensitive);
    genreBox_->addItems(genreNames);
    InputRules::titleField(titleEdit_);
    titleEdit_->setPlaceholderText("Например: Тихий берег");
    yearSpin_ = makeQtOwned<QSpinBox>(this);
    yearSpin_->setRange(0, 2100);
    yearSpin_->setValue(QDate::currentDate().year());

    authorBox_ = makeQtOwned<QComboBox>(this);
    for (const auto& a : authors)
        authorBox_->addItem(QString::fromStdString(a->getFullName()), a->getId());

    pagesSpin_ = makeQtOwned<QSpinBox>(this);
    pagesSpin_->setRange(0, 10000);
    pagesSpin_->setValue(200);
    coverBox_ = makeQtOwned<QComboBox>(this);
    coverBox_->addItems({toString(CoverType::Soft), toString(CoverType::Hard)});
    printRunSpin_ = makeQtOwned<QSpinBox>(this);
    printRunSpin_->setRange(0, 1000000);
    printRunSpin_->setValue(1000);
    printRunSpin_->setSingleStep(100);

    fileSizeSpin_ = makeQtOwned<QDoubleSpinBox>(this);
    fileSizeSpin_->setRange(0.1, 1000.0);
    fileSizeSpin_->setDecimals(1);
    fileSizeSpin_->setValue(5.0);
    fileSizeSpin_->setSuffix(" МБ");
    formatBox_ = makeQtOwned<QComboBox>(this);
    formatBox_->addItems({toString(EBookFormat::PDF), toString(EBookFormat::EPUB),
                          toString(EBookFormat::FB2)});

    auto formOwner = std::make_unique<QFormLayout>();
    form_ = formOwner.get();
    form_->addRow("Тип издания:", typeBox_);
    form_->addRow("Название:", titleEdit_);
    form_->addRow("Жанр:", genreBox_);
    form_->addRow("Год издания:", yearSpin_);
    form_->addRow("Автор:", authorBox_);
    form_->addRow("Страниц:", pagesSpin_);
    form_->addRow("Обложка:", coverBox_);
    form_->addRow("Тираж:", printRunSpin_);
    form_->addRow("Размер файла:", fileSizeSpin_);
    form_->addRow("Формат:", formatBox_);

    docxEdit_->setReadOnly(true);
    docxEdit_->setPlaceholderText("Выберите документ Word (*.docx)");
    auto* docxRow = makeQtOwned<QWidget>(this);
    auto* docxLayout = makeQtOwned<QHBoxLayout>(docxRow);
    docxLayout->setContentsMargins(0, 0, 0, 0);
    docxLayout->addWidget(docxEdit_);
    auto* chooseDocxButton = makeQtOwned<QPushButton>(docxRow, "Выбрать...");
    docxLayout->addWidget(chooseDocxButton);
    form_->addRow("Документ DOCX:", docxRow);
    connect(chooseDocxButton, &QPushButton::clicked, this, &PublicationDialog::chooseDocx);

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &PublicationDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addLayout(form_);
    formOwner.release();
    layout->addWidget(buttons);

    connect(typeBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { updateTypeFields(); });
    updateTypeFields();
    setMinimumWidth(380);

    if (existing) {
        isEditing_ = true;
        setWindowTitle("Изменение издания");
        docxEdit_->setText(QSettings().value(QString("publicationText/%1").arg(existing->getId())).toString());
        titleEdit_->setText(QString::fromStdString(existing->getTitle()));
        int genreIndex = genreBox_->findText(QString::fromStdString(existing->getGenre()));
        if (genreIndex < 0) {
            genreBox_->addItem(QString::fromStdString(existing->getGenre()));
            genreIndex = genreBox_->count() - 1;
        }
        genreBox_->setCurrentIndex(genreIndex);
        yearSpin_->setValue(existing->getYear());
        authorBox_->setCurrentIndex(authorBox_->findData(existing->getAuthorId()));
        if (auto book = dynamic_cast<const PrintBook*>(existing)) {
            typeBox_->setCurrentIndex(0);
            pagesSpin_->setValue(book->getPageCount());
            coverBox_->setCurrentIndex(book->getCoverType() == CoverType::Hard ? 1 : 0);
            printRunSpin_->setValue(book->getPrintRun());
        } else if (auto ebook = dynamic_cast<const EBook*>(existing)) {
            typeBox_->setCurrentIndex(1);
            fileSizeSpin_->setValue(ebook->getFileSizeMb());
            formatBox_->setCurrentIndex(util::toUnderlying(ebook->getFormat()));
        }
        updateTypeFields();
        auto* note = makeQtOwned<QLabel>(this, "Можно изменить все данные, включая тип издания и автора. Договоры по изданию "
                                "будут переоформлены на нового автора, а число страниц обновится в заявках "
                                "на печать, где печать ещё не начата.");
        note->setWordWrap(true);
        note->setStyleSheet("color: #6B5B4B;");
        static_cast<QVBoxLayout*>(this->layout())->insertWidget(1, note);                    
    }
}

void PublicationDialog::chooseDocx() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Выберите документ издания", {}, "Документы Word (*.docx)");
    if (!path.isEmpty()) {
        docxEdit_->setText(path);
    }
}

QString PublicationDialog::docxPath() const {
    return docxEdit_->text().trimmed();
}

void PublicationDialog::setRowVisible(QWidget* field, bool visible) const {
    field->setVisible(visible);
    if (QWidget* label = form_->labelForField(field)) label->setVisible(visible);
}

                                                                         
void PublicationDialog::updateTypeFields() {
    const bool isPrint = typeBox_->currentIndex() == 0;
    for (QWidget* w : std::initializer_list<QWidget*>{pagesSpin_, coverBox_, printRunSpin_})
        setRowVisible(w, isPrint);
    for (QWidget* w : std::initializer_list<QWidget*>{fileSizeSpin_, formatBox_})
        setRowVisible(w, !isPrint);
    adjustSize();
}

PublicationPtr PublicationDialog::getPublication() const {
    const std::string title = titleEdit_->text().trimmed().toStdString();
    const std::string genre = genreBox_->currentText().toStdString();
    const int year = yearSpin_->value();
    const int authorId = authorBox_->currentData().toInt();

    if (typeBox_->currentIndex() == 0) {
        const CoverType cover = coverBox_->currentIndex() == 1 ? CoverType::Hard : CoverType::Soft;
        return std::make_shared<PrintBook>(PrintBookData{0, title, genre, year, authorId,
                                                          pagesSpin_->value(), cover, printRunSpin_->value()});
    }
    return std::make_shared<EBook>(0, title, genre, year, authorId, fileSizeSpin_->value(),
                                   static_cast<EBookFormat>(formatBox_->currentIndex()));
}

void PublicationDialog::validate() const {
    if (docxPath().isEmpty() && !isEditing_) {
        throw InvalidInputException("документ DOCX (выберите файл издания)");
    }
    if (!docxPath().isEmpty() && QFileInfo(docxPath()).suffix().compare("docx", Qt::CaseInsensitive) != 0) {
        throw InvalidInputException("документ DOCX (выберите файл с расширением .docx)");
    }
    if (authorBox_->count() == 0) throw InvalidInputException("автор (сначала добавьте автора)");
    if (const QString title = titleEdit_->text().trimmed();
        title.isEmpty() || !InputRules::isValidTitle(title)) {
        throw InvalidInputException("название (нужна хотя бы одна буква или цифра)");
    }
    if (genreBox_->count() == 0)
        throw InvalidInputException("жанр (сначала добавьте жанр на вкладке «Жанры»)");
}

void PublicationDialog::accept() {
    try {
        validate();
        QDialog::accept();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Проверьте данные", QString::fromStdString(e.what()));
    }
}
