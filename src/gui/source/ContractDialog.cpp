#include "gui/headers/ContractDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QMessageBox>
#include <QVBoxLayout>
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/InvalidInputException.h"

ContractDialog::ContractDialog(const Repository<Author>& authors,
                               const Repository<Publication>& publications, QWidget* parent,
                               const Contract* existing)
    : QDialog(parent), authors_(authors), publications_(publications),
      authorBox_(makeQtOwned<QComboBox>(this)), publicationBox_(makeQtOwned<QComboBox>(this)),
      royaltySpin_(makeQtOwned<QDoubleSpinBox>(this)), signDateEdit_(makeQtOwned<QDateEdit>(this, QDate::currentDate())),
      expiryDateEdit_(makeQtOwned<QDateEdit>(this, QDate::currentDate().addYears(3))) {
    setWindowTitle(existing ? "Изменение условий договора" : "Новый договор");


    for (const auto& a : authors_)
        authorBox_->addItem(QString::fromStdString(a->getFullName()), a->getId());

    royaltySpin_->setRange(0.1, 100.0);
    royaltySpin_->setDecimals(1);
    royaltySpin_->setValue(10.0);
    royaltySpin_->setSuffix(" %");

    signDateEdit_->setCalendarPopup(true);
    signDateEdit_->setDisplayFormat("dd.MM.yyyy");
    expiryDateEdit_->setCalendarPopup(true);
    expiryDateEdit_->setDisplayFormat("dd.MM.yyyy");

    auto form = std::make_unique<QFormLayout>();
    form->addRow("Автор:", authorBox_);
    form->addRow("Издание:", publicationBox_);
    form->addRow("Роялти:", royaltySpin_);
    form->addRow("Дата подписания:", signDateEdit_);
    form->addRow("Действует до:", expiryDateEdit_);

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &ContractDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addLayout(form.get());
    form.release();
    layout->addWidget(buttons);

    connect(authorBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { fillPublications(); });
    fillPublications();

    if (existing) {                                                
        authorBox_->setCurrentIndex(authorBox_->findData(existing->getAuthor()->getId()));
        fillPublications();
        publicationBox_->setCurrentIndex(
            publicationBox_->findData(existing->getPublication()->getId()));
        royaltySpin_->setValue(existing->getRoyaltyPercent());
        signDateEdit_->setDate(
            QDate::fromString(QString::fromStdString(existing->getSignDate()), Qt::ISODate));
        expiryDateEdit_->setDate(
            QDate::fromString(QString::fromStdString(existing->getExpiryDate()), Qt::ISODate));
    }
    setMinimumWidth(380);
}

void ContractDialog::fillPublications() {
    publicationBox_->clear();
    if (authorBox_->count() == 0) return;
    const int aid = authorId();
    for (const auto& p : publications_)
        if (p->getAuthorId() == aid)
            publicationBox_->addItem(QString::fromStdString(p->getTitle()), p->getId());
}

int ContractDialog::authorId() const { return authorBox_->currentData().toInt(); }
int ContractDialog::publicationId() const { return publicationBox_->currentData().toInt(); }
double ContractDialog::royaltyPercent() const { return royaltySpin_->value(); }

std::string ContractDialog::signDate() const {
    return signDateEdit_->date().toString(Qt::ISODate).toStdString();
}

std::string ContractDialog::expiryDate() const {
    return expiryDateEdit_->date().toString(Qt::ISODate).toStdString();
}

void ContractDialog::validate() const {
    if (authorBox_->count() == 0) throw InvalidInputException("автор (сначала добавьте автора)");
    if (publicationBox_->count() == 0)
        throw InvalidInputException("издание (у выбранного автора нет изданий)");
    if (expiryDateEdit_->date() <= signDateEdit_->date())
        throw InvalidInputException("срок действия (должен быть позже даты подписания)");
}

void ContractDialog::accept() {
    try {
        validate();
        QDialog::accept();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Проверьте данные", QString::fromStdString(e.what()));
    }
}
