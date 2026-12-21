#include "gui/headers/SignatureDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "gui/headers/SignatureCanvas.h"

SignatureDialog::SignatureDialog(const QString& contractTitle, const QString& authorName,
                                 const QString& employeeName, const std::string& authorPng,
                                 const std::string& employeePng, bool readOnly, QWidget* parent)
    : QDialog(parent), authorCanvas_(makeQtOwned<SignatureCanvas>(this)),
      employeeCanvas_(makeQtOwned<SignatureCanvas>(this)) {
    setWindowTitle(readOnly ? "Подписи договора (просмотр)" : "Подписание договора");

    auto* header = makeQtOwned<QLabel>(this, contractTitle);
    QFont f = header->font();
    f.setBold(true);
    header->setFont(f);
    header->setWordWrap(true);

    authorCanvas_->loadPng(authorPng);
    employeeCanvas_->loadPng(employeePng);
    authorCanvas_->setReadOnly(readOnly);
    employeeCanvas_->setReadOnly(readOnly);

    auto makeBox = [&](const QString& title, SignatureCanvas* canvas) {
        auto* box = makeQtOwned<QGroupBox>(this, title);
        auto* layout = makeQtOwned<QVBoxLayout>(box);
        layout->addWidget(canvas);
        auto* clearBtn = makeQtOwned<QPushButton>(box, "Очистить подпись");
        clearBtn->setEnabled(!readOnly);
        connect(clearBtn, &QPushButton::clicked, canvas, &SignatureCanvas::clear);
        layout->addWidget(clearBtn, 0, Qt::AlignLeft);
        return box;
    };

    auto canvasesOwner = std::make_unique<QHBoxLayout>();
    auto* canvases = canvasesOwner.get();
    canvases->addWidget(makeBox("Подпись автора: " + authorName, authorCanvas_));
    canvases->addWidget(makeBox("Подпись издательства: " + employeeName, employeeCanvas_));

    auto* hint = makeQtOwned<QLabel>(this, readOnly ? "Режим просмотра: изменять подписи могут только сотрудники."
                                     : "Нарисуйте подпись мышью, пером или пальцем на сенсорном экране.");
    hint->setStyleSheet("color: gray;");

    auto* saveBtn = makeQtOwned<QPushButton>(this, "Сохранить подписи");
    saveBtn->setDefault(true);
    saveBtn->setVisible(!readOnly);
    auto* cancelBtn = makeQtOwned<QPushButton>(this, readOnly ? "Закрыть" : "Отмена");
    connect(saveBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    auto buttonsOwner = std::make_unique<QHBoxLayout>();
    auto* buttons = buttonsOwner.get();
    buttons->addStretch();
    buttons->addWidget(saveBtn);
    buttons->addWidget(cancelBtn);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addWidget(header);
    layout->addLayout(canvases);
    canvasesOwner.release();
    layout->addWidget(hint);
    layout->addLayout(buttons);
    buttonsOwner.release();
}

std::string SignatureDialog::authorPng() const { return authorCanvas_->toPng(); }
std::string SignatureDialog::employeePng() const { return employeeCanvas_->toPng(); }
