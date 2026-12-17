#include "SignatureDialog.h"
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "SignatureCanvas.h"

SignatureDialog::SignatureDialog(const QString& contractTitle, const QString& authorName,
                                 const QString& employeeName, const std::string& authorPng,
                                 const std::string& employeePng, bool readOnly, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(readOnly ? "Подписи договора (просмотр)" : "Подписание договора");

    auto* header = new QLabel(contractTitle);
    QFont f = header->font();
    f.setBold(true);
    header->setFont(f);
    header->setWordWrap(true);

    authorCanvas_ = new SignatureCanvas;
    employeeCanvas_ = new SignatureCanvas;
    authorCanvas_->loadPng(authorPng);
    employeeCanvas_->loadPng(employeePng);
    authorCanvas_->setReadOnly(readOnly);
    employeeCanvas_->setReadOnly(readOnly);

    auto makeBox = [&](const QString& title, SignatureCanvas* canvas) {
        auto* box = new QGroupBox(title);
        auto* layout = new QVBoxLayout(box);
        layout->addWidget(canvas);
        auto* clearBtn = new QPushButton("Очистить подпись");
        clearBtn->setEnabled(!readOnly);
        connect(clearBtn, &QPushButton::clicked, canvas, &SignatureCanvas::clear);
        layout->addWidget(clearBtn, 0, Qt::AlignLeft);
        return box;
    };

    auto* canvases = new QHBoxLayout;
    canvases->addWidget(makeBox("Подпись автора: " + authorName, authorCanvas_));
    canvases->addWidget(makeBox("Подпись издательства: " + employeeName, employeeCanvas_));

    auto* hint = new QLabel(readOnly ? "Режим просмотра: изменять подписи могут только сотрудники."
                                     : "Нарисуйте подпись мышью, пером или пальцем на сенсорном экране.");
    hint->setStyleSheet("color: gray;");

    auto* saveBtn = new QPushButton("Сохранить подписи");
    saveBtn->setDefault(true);
    saveBtn->setVisible(!readOnly);
    auto* cancelBtn = new QPushButton(readOnly ? "Закрыть" : "Отмена");
    connect(saveBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(saveBtn);
    buttons->addWidget(cancelBtn);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(header);
    layout->addLayout(canvases);
    layout->addWidget(hint);
    layout->addLayout(buttons);
}

std::string SignatureDialog::authorPng() const { return authorCanvas_->toPng(); }
std::string SignatureDialog::employeePng() const { return employeeCanvas_->toPng(); }
