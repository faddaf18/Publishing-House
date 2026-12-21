#include "gui/headers/PrintProgressDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>
#include <iterator>
#include <vector>

PrintProgressDialog::PrintProgressDialog(long long printed, long long total, QWidget* parent)
    : QDialog(parent), printedBefore_(printed), total_(total),
      spin_(makeQtOwned<QDoubleSpinBox>(this)), info_(makeQtOwned<QLabel>(this)),
      bar_(makeQtOwned<QProgressBar>(this)) {
    setWindowTitle("Ход печати");


    info_->setTextFormat(Qt::RichText);
    bar_->setRange(0, 100);

    spin_->setDecimals(0);
    spin_->setRange(0.0, static_cast<double>(total_));
    spin_->setSingleStep(static_cast<double>(total_ >= 1000 ? total_ / 1000 : 1));
    spin_->setGroupSeparatorShown(true);
    spin_->setSuffix(" стр.");
    spin_->setValue(static_cast<double>(printed));
    connect(spin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double) { updateInfo(); });

                                                             
    auto gridOwner = std::make_unique<QGridLayout>();
    auto* grid = gridOwner.get();
    grid->addWidget(makeQtOwned<QLabel>(this, "Добавить:"), 0, 0);
    grid->addWidget(makeQtOwned<QLabel>(this, "Убавить:"), 1, 0);
    constexpr std::array<int, 5> steps{5, 10, 25, 50, 100};
    for (int column = 0; column < 5; ++column) {
        const int p = steps[column];
        auto* plus = makeQtOwned<QPushButton>(this, QString("+%1 %").arg(p));
        auto* minus = makeQtOwned<QPushButton>(this, QString::fromUtf8("−") + QString::number(p) + " %");
        connect(plus, &QPushButton::clicked, this, [this, p] { shiftByPercent(p); });
        connect(minus, &QPushButton::clicked, this, [this, p] { shiftByPercent(-p); });
        grid->addWidget(plus, 0, column + 1);
        grid->addWidget(minus, 1, column + 1);
    }
    grid->setColumnStretch(6, 1);

    auto* hint = makeQtOwned<QLabel>(this, "Кнопки сдвигают значение на процент от всего тиража. "
                            "Изменение вступит в силу после нажатия «Сохранить».");
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #6B5B4B;");

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addWidget(info_);
    layout->addWidget(bar_);
    layout->addWidget(makeQtOwned<QLabel>(this, "Напечатано страниц (точное значение):"));
    layout->addWidget(spin_);
    layout->addLayout(grid);
    gridOwner.release();
    layout->addWidget(hint);
    layout->addWidget(buttons);
    setMinimumWidth(620);
    updateInfo();
}

long long PrintProgressDialog::printedPages() const {
    return std::llround(spin_->value());
}

void PrintProgressDialog::shiftByPercent(int percent) {
    const double delta = static_cast<double>(total_) * percent / 100.0;
    spin_->setValue(std::round(spin_->value() + delta));                                                
}

void PrintProgressDialog::updateInfo() {
    const long long value = printedPages();
    const int percent = total_ > 0 ? static_cast<int>(static_cast<double>(value) * 100.0 / static_cast<double>(total_)) : 0;
    const int percentBefore =
        total_ > 0 ? static_cast<int>(static_cast<double>(printedBefore_) * 100.0 / static_cast<double>(total_)) : 0;
    const QLocale locale = QLocale::system();
    info_->setText(QString("Сейчас: <b>%1</b> из %2 стр. (%3 %)<br>Было: %4 стр. (%5 %)")
                       .arg(locale.toString(static_cast<qlonglong>(value)))
                       .arg(locale.toString(static_cast<qlonglong>(total_)))
                       .arg(percent)
                       .arg(locale.toString(static_cast<qlonglong>(printedBefore_)))
                       .arg(percentBefore));
    bar_->setValue(percent);
    bar_->setFormat(QString("%1 %").arg(percent));
}
