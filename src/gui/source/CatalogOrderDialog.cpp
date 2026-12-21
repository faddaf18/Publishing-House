#include "gui/headers/CatalogOrderDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include "gui/headers/InputRules.h"

CatalogOrderDialog::CatalogOrderDialog(const QString& title, long long available, double price, QWidget* parent)
    : QDialog(parent), price_(price), customerEdit_(makeQtOwned<QLineEdit>(this)),
      quantitySpin_(makeQtOwned<QSpinBox>(this)), totalLabel_(makeQtOwned<QLabel>(this)) {
    setWindowTitle("Заказ экземпляров: " + title);


    InputRules::titleField(customerEdit_);
    customerEdit_->setPlaceholderText("Книжный магазин или ФИО покупателя");
    quantitySpin_->setRange(1, static_cast<int>(std::min<long long>(std::max<long long>(available, 1), 1000000)));
    quantitySpin_->setSuffix(" экз.");
    connect(quantitySpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { updateTotal(); });

    auto* info = makeQtOwned<QLabel>(this, QString("На складе доступно: <b>%1 экз.</b> · Цена экземпляра: <b>%2 BYN</b>")
                                .arg(available)
                                .arg(QString::number(price, 'f', 2)));
    auto form = std::make_unique<QFormLayout>();
    form->addRow("Покупатель:", customerEdit_);
    form->addRow("Количество:", quantitySpin_);
    form->addRow("Сумма заказа:", totalLabel_);

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Оформить заказ");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, this, &CatalogOrderDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addWidget(info);
    layout->addLayout(form.get());
    form.release();
    layout->addWidget(buttons);
    setMinimumWidth(480);
    updateTotal();
}

void CatalogOrderDialog::updateTotal() {
    totalLabel_->setText(QString("<b>%1 BYN</b>").arg(QString::number(quantitySpin_->value() * price_, 'f', 2)));
}

void CatalogOrderDialog::setCustomer(const QString& name) { customerEdit_->setText(name); }
std::string CatalogOrderDialog::customer() const { return customerEdit_->text().trimmed().toStdString(); }
int CatalogOrderDialog::quantity() const { return quantitySpin_->value(); }

void CatalogOrderDialog::accept() {
    if (customerEdit_->text().trimmed().length() < 2) {
        QMessageBox::warning(this, "Проверьте данные", "Укажите покупателя (не короче 2 символов).");
        return;
    }
    QDialog::accept();
}
