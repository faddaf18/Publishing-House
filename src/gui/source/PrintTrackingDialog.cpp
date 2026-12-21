#include "gui/headers/PrintTrackingDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QStringList>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include "gui/headers/PrintProgressDialog.h"
#include "core/headers/Utils.h"
#include "core/headers/exceptions/PublishingException.h"

PrintTrackingDialog::PrintTrackingDialog(PublishingHouse& house, int requestId, int employeeId,
                                         bool canEdit, QWidget* parent)
    : QDialog(parent), house_(house), requestId_(requestId), employeeId_(employeeId), canEdit_(canEdit),
      info_(makeQtOwned<QLabel>(this)), bar_(makeQtOwned<QProgressBar>(this)),
      history_(makeQtOwned<QTableWidget>(this, 0, 4)),
      statusBtn_(makeQtOwned<QPushButton>(this, "Сменить статус…")),
      progressBtn_(makeQtOwned<QPushButton>(this, "Обновить ход печати…")),
      extraBtn_(makeQtOwned<QPushButton>(this, "Доп. расходы…")),
      undoBtn_(makeQtOwned<QPushButton>(this, "Отменить последнее действие")) {
    setWindowTitle(QString("Заявка на печать №%1").arg(requestId));
    resize(760, 620);


    info_->setWordWrap(true);
    info_->setTextFormat(Qt::RichText);
    bar_->setRange(0, 100);


    history_->setHorizontalHeaderLabels({"Дата", "Статус", "Сотрудник", "Примечание"});
    history_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    history_->setSelectionBehavior(QAbstractItemView::SelectRows);
    history_->verticalHeader()->setVisible(false);
    history_->setAlternatingRowColors(true);
    history_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    history_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    auto* pdfBtn = makeQtOwned<QPushButton>(this, "Заказ-наряд в PDF");
    auto* closeBtn = makeQtOwned<QPushButton>(this, "Закрыть");
    connect(undoBtn_, &QPushButton::clicked, this, [this] { undoLastAction(); });
    connect(statusBtn_, &QPushButton::clicked, this, [this] { changeStatus(); });
    connect(progressBtn_, &QPushButton::clicked, this, [this] { changeProgress(); });
    connect(extraBtn_, &QPushButton::clicked, this, [this] { changeExtra(); });
    connect(pdfBtn, &QPushButton::clicked, this, [this] { emit exportRequested(requestId_); });
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    auto buttonsOwner = std::make_unique<QHBoxLayout>();
    auto* buttons = buttonsOwner.get();
    buttons->addWidget(statusBtn_);
    buttons->addWidget(progressBtn_);
    buttons->addWidget(extraBtn_);
    buttons->addWidget(undoBtn_);
    buttons->addStretch();
    buttons->addWidget(pdfBtn);
    buttons->addWidget(closeBtn);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addWidget(info_);
    layout->addWidget(bar_);
    layout->addWidget(makeQtOwned<QLabel>(this, "<b>История заявки</b>"));
    layout->addWidget(history_, 1);
    layout->addLayout(buttons);
    buttonsOwner.release();
    refresh();
}

void PrintTrackingDialog::refresh() {
    try {
        const auto r = house_.printRequests().findById(requestId_);
        const auto pub = house_.publications().findById(r->getPublicationId());
        const auto shop = house_.printShops().findById(r->getShopId());
        const double estimate = r->estimate(*shop);
        const double spent = r->spent(*shop);
        const bool overdue = r->isActive() && r->getPlannedDate() < util::todayIso();
        auto E = [](const std::string& s) { return QString::fromStdString(s).toHtmlEscaped(); };

        info_->setText(
            QString("<h3 style='color:#7A1F2B;'>«%1» — %2</h3>"
                    "Автор: %3<br>Типография: %4, %5 (%6)<br>"
                    "Тираж: <b>%7 экз.</b>, страниц в книге: %8, всего страниц: %9<br>"
                    "Переплёт: %10 · Срочность: %11<br>"
                    "Срок готовности: <b%12>%13</b>%14<br>"
                    "Смета: <b>%15 BYN</b> · Затрачено: <b>%16 BYN</b> · Остаток по смете: %17 BYN "
                    "(в т. ч. доп. расходы: %18 BYN)%19")
                .arg(E(pub->getTitle()), QString::fromUtf8(toString(r->getStatus())))
                .arg(E(house_.authors().findById(pub->getAuthorId())->getFullName()), E(shop->getName()),
                     E(shop->getCity()), E(shop->getAddress()))
                .arg(r->getCopies())
                .arg(r->getPagesPerCopy())
                .arg(r->totalPages())
                .arg(QString::fromUtf8(toString(r->getBinding())), QString::fromUtf8(toString(r->getPriority())))
                .arg(QString(overdue ? " style='color:#B01E1E;'" : ""), E(util::isoToRu(r->getPlannedDate())),
                     QString(overdue ? " — просрочено" : ""))
                .arg(QString::fromStdString(util::formatMoney(estimate)), QString::fromStdString(util::formatMoney(spent)),
                     QString::fromStdString(util::formatMoney(estimate - spent)),
                     QString::fromStdString(util::formatMoney(r->getExtraCosts())),
                     r->getNote().empty() ? QString() : "<br>Примечание: " + E(r->getNote())));

        bar_->setValue(r->progressPercent());
        bar_->setFormat(QString("Напечатано %1 из %2 стр. (%p%)").arg(r->getPrintedPages()).arg(r->totalPages()));

        const auto& events = r->getHistory();
        history_->setRowCount(static_cast<int>(events.size()));
        for (int i = 0; i < static_cast<int>(events.size()); ++i) {
            const PrintEvent& ev = events[i];
            std::string who = "—";
            if (ev.employeeId != 0 && house_.employees().containsId(ev.employeeId)) {
                who = house_.employees().findById(ev.employeeId)->getFullName();
            }
            auto dateItem = std::make_unique<QTableWidgetItem>(QString::fromStdString(util::isoToRu(ev.date)));
            history_->setItem(i, 0, dateItem.release());
            auto statusItem = std::make_unique<QTableWidgetItem>(QString::fromUtf8(toString(ev.status)));
            history_->setItem(i, 1, statusItem.release());
            auto employeeItem = std::make_unique<QTableWidgetItem>(QString::fromStdString(who));
            history_->setItem(i, 2, employeeItem.release());
            auto noteItem = std::make_unique<QTableWidgetItem>(QString::fromStdString(ev.note));
            history_->setItem(i, 3, noteItem.release());
        }
        history_->scrollToBottom();

        const bool inProgress = r->getStatus() == PrintStatus::Approved || r->getStatus() == PrintStatus::Printing;
        statusBtn_->setEnabled(canEdit_ && !allowedNext(r->getStatus()).empty());
        progressBtn_->setEnabled(canEdit_ && inProgress);
        progressBtn_->setToolTip(inProgress ? QString() : "Ход печати меняется, когда заявка согласована или печатается");
        extraBtn_->setEnabled(canEdit_ && !r->isFinal());
        undoBtn_->setEnabled(canEdit_ && r->canUndo());
        undoBtn_->setToolTip(r->canUndo() ? "Отменить: " + QString::fromStdString(r->getHistory().back().note)
                                          : QString("Отменять нечего: в истории только создание заявки"));
    } catch (const PublishingException& e) {
        info_->setText(QString::fromStdString(e.what()));
    }
}

void PrintTrackingDialog::changeStatus() {
    try {
        const auto r = house_.printRequests().findById(requestId_);
        const auto next = allowedNext(r->getStatus());
        if (next.empty()) {
            QMessageBox::information(this, "Статус", "Заявка завершена, статус больше не меняется.");
            return;
        }
        QStringList items;
        for (PrintStatus s : next) items << QString::fromUtf8(toString(s));
        bool ok = false;
        const QString chosen = QInputDialog::getItem(this, "Новый статус", "Перевести заявку в статус:", items, 0, false, &ok);
        if (!ok) return;
        const QString note = QInputDialog::getText(this, "Примечание", "Примечание к изменению (необязательно):",
                                                   QLineEdit::Normal, QString(), &ok);
        if (!ok) return;
        house_.changePrintStatus(requestId_, next[items.indexOf(chosen)], employeeId_, util::todayIso(),
                                 note.trimmed().toStdString());
        emit changed();
        refresh();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Статус не изменён", QString::fromStdString(e.what()));
    }
}

void PrintTrackingDialog::changeProgress() {
    try {
        const auto r = house_.printRequests().findById(requestId_);
        PrintProgressDialog dialog(r->getPrintedPages(), r->totalPages(), this);
        if (dialog.exec() != QDialog::Accepted) return;
        if (dialog.printedPages() == r->getPrintedPages()) return;                            
        house_.updatePrintProgress(requestId_, dialog.printedPages(), employeeId_, util::todayIso());
        emit changed();
        refresh();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Ход печати не изменён", QString::fromStdString(e.what()));
    }
}

void PrintTrackingDialog::changeExtra() {
    try {
        const auto r = house_.printRequests().findById(requestId_);
        bool ok = false;
        const double value = QInputDialog::getDouble(this, "Дополнительные расходы",
                                                     "Доставка, срочность, упаковка и т. п. (BYN):",
                                                     r->getExtraCosts(), 0.0, 1000000.0, 2, &ok);
        if (!ok || value == r->getExtraCosts()) return;
        house_.updatePrintRequest(requestId_, {r->getShopId(), r->getCopies(), r->getBinding(), r->getPriority(),
                                              value, r->getNote()}, employeeId_, util::todayIso());
        emit changed();
        refresh();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Расходы не изменены", QString::fromStdString(e.what()));
    }
}

                                                                                            
void PrintTrackingDialog::undoLastAction() {
    try {
        const auto r = house_.printRequests().findById(requestId_);
        if (!r->canUndo()) {
            QMessageBox::information(this, "Отмена действия", "Отменять нечего или это действие записано старой версией программы.");
            return;
        }
        const PrintEvent& last = r->getHistory().back();
        if (const QString text = QString("Отменить последнее действие?\n\n%1 — %2\n«%3»\n\nСтатус, ход печати и расходы вернутся к прежним значениям.")
                                      .arg(QString::fromStdString(util::isoToRu(last.date)),
                                           QString::fromUtf8(toString(last.status)),
                                           QString::fromStdString(last.note));
            QMessageBox::question(this, "Отмена действия", text) != QMessageBox::Yes) {
            return;
        }
        house_.undoPrintAction(requestId_);
        emit changed();
        refresh();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Действие не отменено", QString::fromStdString(e.what()));
    }
}
