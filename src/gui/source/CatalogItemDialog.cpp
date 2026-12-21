#include "gui/headers/CatalogItemDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QVBoxLayout>

CatalogItemDialog::CatalogItemDialog(const QString& title, const CatalogItem& item, QWidget* parent)
    : QDialog(parent), priceSpin_(makeQtOwned<QDoubleSpinBox>(this)),
      minStockSpin_(makeQtOwned<QSpinBox>(this)),
      annotationEdit_(makeQtOwned<QPlainTextEdit>(this, QString::fromStdString(item.getAnnotation()))) {
    setWindowTitle("Данные каталога: " + title);


    priceSpin_->setRange(0.01, 100000.0);
    priceSpin_->setDecimals(2);
    priceSpin_->setSuffix(" BYN");
    priceSpin_->setValue(item.getPrice());
    minStockSpin_->setRange(0, 1000000);
    minStockSpin_->setSuffix(" экз.");
    minStockSpin_->setValue(item.getMinStock());
    annotationEdit_->setPlaceholderText("Краткое описание книги для каталога");
    annotationEdit_->setMinimumHeight(110);

    auto form = std::make_unique<QFormLayout>();
    form->addRow("Цена экземпляра:", priceSpin_);
    form->addRow("Предупреждать, когда меньше:", minStockSpin_);
    form->addRow("Аннотация:", annotationEdit_);

    auto* hint = makeQtOwned<QLabel>(this, "Цена фиксируется в заказе в момент оформления: позже её изменение старые заказы не затрагивает.");
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #6B5B4B;");

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addLayout(form.get());
    form.release();
    layout->addWidget(hint);
    layout->addWidget(buttons);
    setMinimumWidth(500);
}

double CatalogItemDialog::price() const { return priceSpin_->value(); }
int CatalogItemDialog::minStock() const { return minStockSpin_->value(); }

std::string CatalogItemDialog::annotation() const {
    QString text = annotationEdit_->toPlainText();
    text.replace('\n', ' ').replace('\r', ' ').replace('\t', ' ');
    return text.simplified().left(600).toStdString();
}
