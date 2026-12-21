#include <utility>
#include "gui/headers/QtOwnership.h"
#include <memory>
#include "gui/headers/PrintRequestDialog.h"
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>
#include <initializer_list>
#include "gui/headers/InputRules.h"
#include "core/headers/PrintBook.h"
#include "core/headers/Utils.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/exceptions/PublishingException.h"

PrintRequestDialog::PrintRequestDialog(const PublishingHouse& house, QWidget* parent,
                                       const PrintRequest* existing)
    : QDialog(parent), house_(house), editMode_(existing != nullptr),
      publicationBox_(makeQtOwned<QComboBox>(this)) {
    setWindowTitle(existing ? "Изменение заявки на печать" : "Новая заявка на печать");

    for (const auto& p : house_.publications()) {                                          
        if (auto book = std::dynamic_pointer_cast<PrintBook>(p))
            publicationBox_->addItem(QString("%1 (%2 стр.)").arg(QString::fromStdString(book->getTitle())).arg(book->getPageCount()),
                                     book->getId());
    }
    shopBox_ = makeQtOwned<QComboBox>(this);
    for (const auto& s : house_.printShops())
        shopBox_->addItem(QString::fromStdString(s->getName() + ", " + s->getCity()), s->getId());

    copiesSpin_ = makeQtOwned<QSpinBox>(this);
    copiesSpin_->setRange(1, 1000000);
    copiesSpin_->setSingleStep(100);
    copiesSpin_->setSuffix(" экз.");
    bindingBox_ = makeQtOwned<QComboBox>(this);
    for (BindingType b : {BindingType::Perfect, BindingType::Hardcover, BindingType::Sewn, BindingType::Spiral})
        bindingBox_->addItem(QString::fromUtf8(toString(b)), util::toUnderlying(b));
    priorityBox_ = makeQtOwned<QComboBox>(this);
    priorityBox_->addItem(QString::fromUtf8(toString(PrintPriority::Normal)), util::toUnderlying(PrintPriority::Normal));
    priorityBox_->addItem(QString::fromUtf8(toString(PrintPriority::Urgent)) + " (+20 % к стоимости, срок короче)",
                          util::toUnderlying(PrintPriority::Urgent));

                                                         
    statusBox_ = makeQtOwned<QComboBox>(this);
    for (int s = 0; s <= 6; ++s)
        statusBox_->addItem(QString::fromUtf8(toString(static_cast<PrintStatus>(s))), s);
    printedSpin_ = makeQtOwned<QDoubleSpinBox>(this);                                                                        
    printedSpin_->setDecimals(0);
    printedSpin_->setRange(0.0, 10000000000.0);
    printedSpin_->setGroupSeparatorShown(true);
    printedSpin_->setSuffix(" стр.");
    createdEdit_ = makeQtOwned<QDateEdit>(this, QDate::currentDate());
    createdEdit_->setCalendarPopup(true);
    createdEdit_->setDisplayFormat("dd.MM.yyyy");
    plannedEdit_ = makeQtOwned<QDateEdit>(this, QDate::currentDate().addDays(14));
    plannedEdit_->setCalendarPopup(true);
    plannedEdit_->setDisplayFormat("dd.MM.yyyy");
    creatorBox_ = makeQtOwned<QComboBox>(this);
    creatorBox_->addItem("не указан", 0);
    for (const auto& e : house_.employees())
        creatorBox_->addItem(QString::fromStdString(e->getFullName()), e->getId());

    extraSpin_ = makeQtOwned<QDoubleSpinBox>(this);
    extraSpin_->setRange(0.0, 1000000.0);
    extraSpin_->setDecimals(2);
    extraSpin_->setSuffix(" BYN");
    noteEdit_ = makeQtOwned<QLineEdit>(this);
    InputRules::titleField(noteEdit_);
    noteEdit_->setPlaceholderText("Необязательно: например, «допечатка», «к ярмарке»");
    summary_ = makeQtOwned<QLabel>(this);
    summary_->setWordWrap(true);
    summary_->setStyleSheet("padding: 8px; border: 1px solid #D9CBB3; background-color: #FBF7EE;");

    auto formOwner = std::make_unique<QFormLayout>();
    form_ = formOwner.get();
    form_->addRow("Издание:", publicationBox_);
    form_->addRow("Типография (место печати):", shopBox_);
    form_->addRow("Тираж:", copiesSpin_);
    form_->addRow("Тип переплёта:", bindingBox_);
    form_->addRow("Срочность:", priorityBox_);
    form_->addRow("Статус:", statusBox_);
    form_->addRow("Напечатано страниц:", printedSpin_);
    form_->addRow("Доп. расходы (доставка и т. п.):", extraSpin_);
    form_->addRow("Дата создания:", createdEdit_);
    form_->addRow("Плановая дата готовности:", plannedEdit_);
    form_->addRow("Кто создал заявку:", creatorBox_);
    form_->addRow("Примечание:", noteEdit_);
    for (QWidget* w : std::initializer_list<QWidget*>{statusBox_, printedSpin_, createdEdit_, plannedEdit_, creatorBox_})
        setRowVisible(w, editMode_);

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &PrintRequestDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addLayout(form_);
    formOwner.release();
    layout->addWidget(summary_);
    if (editMode_) {
        auto* hint = makeQtOwned<QLabel>(this, "Изменить можно любое поле. Статус и число напечатанных страниц должны соответствовать "
                                "друг другу (например, «Переплёт» возможен только когда напечатан весь тираж). "
                                "Изменение записывается в историю заявки и его можно отменить.");
        hint->setWordWrap(true);
        hint->setStyleSheet("color: #6B5B4B;");
        layout->addWidget(hint);
    }
    layout->addWidget(buttons);
    setMinimumWidth(600);

                                                                                   
    connect(publicationBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (!editMode_)
            if (auto book = std::dynamic_pointer_cast<PrintBook>(house_.findPublication(publicationId())))
                copiesSpin_->setValue(book->getPrintRun());
        updateSummary();
    });
    for (const QComboBox* box : {shopBox_, bindingBox_, priorityBox_})
        connect(box, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { updateSummary(); });
    connect(copiesSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { updateSummary(); });
    connect(extraSpin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double) { updateSummary(); });

    if (existing) {
        publicationBox_->setCurrentIndex(publicationBox_->findData(existing->getPublicationId()));
        shopBox_->setCurrentIndex(shopBox_->findData(existing->getShopId()));
        copiesSpin_->setValue(static_cast<int>(existing->getCopies()));
        bindingBox_->setCurrentIndex(bindingBox_->findData(util::toUnderlying(existing->getBinding())));
        priorityBox_->setCurrentIndex(priorityBox_->findData(util::toUnderlying(existing->getPriority())));
        statusBox_->setCurrentIndex(statusBox_->findData(util::toUnderlying(existing->getStatus())));
        printedSpin_->setValue(static_cast<double>(existing->getPrintedPages()));
        extraSpin_->setValue(existing->getExtraCosts());
        createdEdit_->setDate(QDate::fromString(QString::fromStdString(existing->getCreatedDate()), Qt::ISODate));
        plannedEdit_->setDate(QDate::fromString(QString::fromStdString(existing->getPlannedDate()), Qt::ISODate));
        creatorBox_->setCurrentIndex(creatorBox_->findData(existing->getEmployeeId()));
        noteEdit_->setText(QString::fromStdString(existing->getNote()));
    } else if (publicationBox_->count() > 0) {
        if (auto book = std::dynamic_pointer_cast<PrintBook>(house_.findPublication(publicationId())))
            copiesSpin_->setValue(book->getPrintRun());
    }
    updateSummary();
}

void PrintRequestDialog::setRowVisible(QWidget* field, bool visible) const {
    field->setVisible(visible);
    if (QWidget* label = form_->labelForField(field)) label->setVisible(visible);
}

void PrintRequestDialog::selectPublication(int publicationId) {
    const int index = publicationBox_->findData(publicationId);
    if (index >= 0) publicationBox_->setCurrentIndex(index);
}

int PrintRequestDialog::publicationId() const { return publicationBox_->currentData().toInt(); }
int PrintRequestDialog::shopId() const { return shopBox_->currentData().toInt(); }
long long PrintRequestDialog::copies() const { return copiesSpin_->value(); }
BindingType PrintRequestDialog::binding() const { return static_cast<BindingType>(bindingBox_->currentData().toInt()); }
PrintPriority PrintRequestDialog::priority() const { return static_cast<PrintPriority>(priorityBox_->currentData().toInt()); }
double PrintRequestDialog::extraCosts() const { return extraSpin_->value(); }
std::string PrintRequestDialog::note() const { return noteEdit_->text().trimmed().toStdString(); }

PrintRequestData PrintRequestDialog::data() const {
    PrintRequestData d;
    d.publicationId = publicationId();
    d.shopId = shopId();
    d.copies = copies();
    d.binding = binding();
    d.priority = priority();
    d.status = static_cast<PrintStatus>(statusBox_->currentData().toInt());
    d.printedPages = std::llround(printedSpin_->value());
    d.extraCosts = extraCosts();
    d.createdDate = createdEdit_->date().toString(Qt::ISODate).toStdString();
    d.plannedDate = plannedEdit_->date().toString(Qt::ISODate).toStdString();
    d.creatorId = creatorBox_->currentData().toInt();
    d.note = note();
    return d;
}

void PrintRequestDialog::updateSummary() {
    if (publicationBox_->count() == 0 || shopBox_->count() == 0) {
        summary_->setText("Нет печатных изданий или типографий.");
        return;
    }
    try {
        auto book = std::dynamic_pointer_cast<PrintBook>(house_.findPublication(publicationId()));
        auto shop = house_.printShops().findById(shopId());
        if (!book) return;
        const double estimate =
            calcPrintEstimate(*shop, copies(), book->getPageCount(), binding(), priority(), extraCosts());
        const int days = calcPrintDays(copies(), binding(), priority());
        summary_->setText(QString("<b>Предварительный расчёт.</b> Всего страниц тиража: %1. Смета: <b>%2 BYN</b>. "
                                  "Срок печати: %3 дн. (до %4).")
                              .arg(copies() * book->getPageCount())
                              .arg(QString::number(estimate, 'f', 2))
                              .arg(days)
                              .arg(QString::fromStdString(util::isoToRu(util::addDays(util::todayIso(), days)))));
    } catch (const PublishingException&) {
        summary_->clear();
    }
}

void PrintRequestDialog::accept() {
    if (publicationBox_->count() == 0) {
        QMessageBox::warning(this, "Нет изданий", "Для печати нужна хотя бы одна печатная книга. Добавьте её на вкладке «Издания».");
        return;
    }
    if (shopBox_->count() == 0) {
        QMessageBox::warning(this, "Нет типографий", "Сначала добавьте типографию на вкладке «Типографии».");
        return;
    }
    if (editMode_ && plannedEdit_->date() < createdEdit_->date()) {
        QMessageBox::warning(this, "Проверьте данные", "Плановая дата готовности не может быть раньше даты создания.");
        return;
    }
    QDialog::accept();
}
