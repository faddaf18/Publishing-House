#include "gui/headers/PrintShopDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QVBoxLayout>
#include "gui/headers/InputRules.h"
#include "core/headers/Utils.h"
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/InvalidInputException.h"

PrintShopDialog::PrintShopDialog(QWidget* parent, const PrintShop* existing)
    : QDialog(parent), nameEdit_(makeQtOwned<QLineEdit>(this)),
      cityEdit_(makeQtOwned<QLineEdit>(this)), addressEdit_(makeQtOwned<QLineEdit>(this)),
      priceSpin_(makeQtOwned<QDoubleSpinBox>(this)), setupSpin_(makeQtOwned<QDoubleSpinBox>(this)) {
    setWindowTitle(existing ? "Изменение типографии" : "Новая типография");
    InputRules::titleField(nameEdit_);
    InputRules::nameField(cityEdit_);
    InputRules::titleField(addressEdit_);
    nameEdit_->setPlaceholderText("Типография «Печатный двор»");
    cityEdit_->setPlaceholderText("Минск");
    addressEdit_->setPlaceholderText("ул. Могилёвская, 10");

    priceSpin_->setRange(0.001, 10.0);
    priceSpin_->setDecimals(3);
    priceSpin_->setSingleStep(0.005);
    priceSpin_->setValue(0.06);
    priceSpin_->setSuffix(" BYN за страницу");
    setupSpin_->setRange(0.0, 100000.0);
    setupSpin_->setDecimals(2);
    setupSpin_->setValue(100.0);
    setupSpin_->setSuffix(" BYN");

    if (existing) {
        nameEdit_->setText(QString::fromStdString(existing->getName()));
        cityEdit_->setText(QString::fromStdString(existing->getCity()));
        addressEdit_->setText(QString::fromStdString(existing->getAddress()));
        priceSpin_->setValue(existing->getPricePerPage());
        setupSpin_->setValue(existing->getSetupFee());
    }

    auto formOwner = std::make_unique<QFormLayout>();
    auto* form = formOwner.get();
    form->addRow("Название:", nameEdit_);
    form->addRow("Город:", cityEdit_);
    form->addRow("Адрес:", addressEdit_);
    form->addRow("Цена печати:", priceSpin_);
    form->addRow("Приладка заказа:", setupSpin_);

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &PrintShopDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addLayout(form);
    formOwner.release();
    layout->addWidget(buttons);
    setMinimumWidth(460);
}

std::string PrintShopDialog::name() const { return nameEdit_->text().trimmed().toStdString(); }
std::string PrintShopDialog::city() const { return cityEdit_->text().trimmed().toStdString(); }
std::string PrintShopDialog::address() const { return addressEdit_->text().trimmed().toStdString(); }
double PrintShopDialog::pricePerPage() const { return priceSpin_->value(); }
double PrintShopDialog::setupFee() const { return setupSpin_->value(); }

void PrintShopDialog::accept() {
    try {
        if (name().size() < 3 || !util::isValidTitle(name(), 100)) throw InvalidInputException("название типографии");
        if (!util::isValidName(city())) throw InvalidInputException("город (только буквы, пробел, дефис)");
        if (!util::isValidTitle(address(), 150)) throw InvalidInputException("адрес");
        QDialog::accept();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Проверьте данные", QString::fromStdString(e.what()));
    }
}
