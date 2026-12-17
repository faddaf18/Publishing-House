#include <utility>
#include "PublicationDialog.h"
#include <QComboBox>
#include <QDate>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>
#include <QStringList>
#include <QVBoxLayout>
#include <initializer_list>
#include "core/EBook.h"
#include "core/Exceptions.h"
#include "core/PrintBook.h"
#include "core/Utils.h"
#include "InputRules.h"

PublicationDialog::PublicationDialog(const Repository<Author>& authors,
                                     const Repository<Genre>& genres, QWidget* parent,
                                     const Publication* existing)
    : QDialog(parent) {
    setWindowTitle("Новое издание");

    typeBox_ = new QComboBox;
    typeBox_->addItems({"Печатная книга", "Электронная книга"});
    titleEdit_ = new QLineEdit;
    genreBox_ = new QComboBox;
    QStringList genreNames;
    for (const auto& g : genres) genreNames << QString::fromStdString(g->getName());
    genreNames.sort(Qt::CaseInsensitive);
    genreBox_->addItems(genreNames);
    InputRules::titleField(titleEdit_);
    titleEdit_->setPlaceholderText("Например: Тихий берег");
    yearSpin_ = new QSpinBox;
    yearSpin_->setRange(0, 2100);
    yearSpin_->setValue(QDate::currentDate().year());

    authorBox_ = new QComboBox;
    for (const auto& a : authors)
        authorBox_->addItem(QString::fromStdString(a->getFullName()), a->getId());

    pagesSpin_ = new QSpinBox;
    pagesSpin_->setRange(0, 10000);
    pagesSpin_->setValue(200);
    coverBox_ = new QComboBox;
    coverBox_->addItems({toString(CoverType::Soft), toString(CoverType::Hard)});
    printRunSpin_ = new QSpinBox;
    printRunSpin_->setRange(0, 1000000);
    printRunSpin_->setValue(1000);
    printRunSpin_->setSingleStep(100);

    fileSizeSpin_ = new QDoubleSpinBox;
    fileSizeSpin_->setRange(0.1, 1000.0);
    fileSizeSpin_->setDecimals(1);
    fileSizeSpin_->setValue(5.0);
    fileSizeSpin_->setSuffix(" МБ");
    formatBox_ = new QComboBox;
    formatBox_->addItems({toString(EBookFormat::PDF), toString(EBookFormat::EPUB),
                          toString(EBookFormat::FB2)});

    form_ = new QFormLayout;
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

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &PublicationDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form_);
    layout->addWidget(buttons);

    connect(typeBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { updateTypeFields(); });
    updateTypeFields();
    setMinimumWidth(380);

    if (existing) {                                                   
        setWindowTitle("Изменение издания");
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
            formatBox_->setCurrentIndex(static_cast<int>(ebook->getFormat()));
        }
        updateTypeFields();
        auto* note = new QLabel("Можно изменить все данные, включая тип издания и автора. Договоры по изданию "
                                "будут переоформлены на нового автора, а число страниц обновится в заявках "
                                "на печать, где печать ещё не начата.");
        note->setWordWrap(true);
        note->setStyleSheet("color: #6B5B4B;");
        static_cast<QVBoxLayout*>(this->layout())->insertWidget(1, note);                    
    }
}

void PublicationDialog::setRowVisible(QWidget* field, bool visible) {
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
        return std::make_shared<PrintBook>(0, title, genre, year, authorId, pagesSpin_->value(),
                                           cover, printRunSpin_->value());
    }
    return std::make_shared<EBook>(0, title, genre, year, authorId, fileSizeSpin_->value(),
                                   static_cast<EBookFormat>(formatBox_->currentIndex()));
}

void PublicationDialog::validate() {
    if (authorBox_->count() == 0) throw InvalidInputException("автор (сначала добавьте автора)");
    const QString title = titleEdit_->text().trimmed();
    if (title.isEmpty() || !InputRules::isValidTitle(title))
        throw InvalidInputException("название (нужна хотя бы одна буква или цифра)");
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
