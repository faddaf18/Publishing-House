#include "gui/headers/SubmissionDialog.h"

#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "gui/headers/InputRules.h"
#include "core/headers/Utils.h"
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/InvalidInputException.h"

SubmissionDialog::SubmissionDialog(QWidget* parent)
    : QDialog(parent),
      lastNameEdit_(makeQtOwned<QLineEdit>(this)),
      firstNameEdit_(makeQtOwned<QLineEdit>(this)),
      middleNameEdit_(makeQtOwned<QLineEdit>(this)),
      emailEdit_(makeQtOwned<QLineEdit>(this)),
      phoneEdit_(makeQtOwned<QLineEdit>(this)),
      titleEdit_(makeQtOwned<QLineEdit>(this)),
      genreEdit_(makeQtOwned<QLineEdit>(this)),
      fileEdit_(makeQtOwned<QLineEdit>(this)) {
    setWindowTitle("Предложить произведение на редактуру");
    fileEdit_->setReadOnly(true);

    InputRules::nameField(lastNameEdit_, 60);
    InputRules::nameField(firstNameEdit_, 60);
    InputRules::nameField(middleNameEdit_, 60);
    InputRules::emailField(emailEdit_);
    InputRules::phoneField(phoneEdit_);
    InputRules::titleField(titleEdit_);
    InputRules::nameField(genreEdit_, 80);

    lastNameEdit_->setPlaceholderText("Иванов");
    firstNameEdit_->setPlaceholderText("Алексей");
    middleNameEdit_->setPlaceholderText("Сергеевич");
    emailEdit_->setPlaceholderText("name@example.by");
    phoneEdit_->setPlaceholderText("+375 29 123-45-67");
    titleEdit_->setPlaceholderText("Название произведения");
    genreEdit_->setPlaceholderText("Например: Фантастика");
    fileEdit_->setPlaceholderText("Файл DOCX не выбран");

    connect(phoneEdit_, &QLineEdit::editingFinished, this, [this] {
        const std::string normalized = util::normalizePhone(phoneEdit_->text().toStdString());
        if (!normalized.empty()) phoneEdit_->setText(QString::fromStdString(normalized));
    });

    auto* fileRow = makeQtOwned<QWidget>(this);
    auto* fileLayout = makeQtOwned<QHBoxLayout>(fileRow);
    fileLayout->setContentsMargins(0, 0, 0, 0);
    auto* browseButton = makeQtOwned<QPushButton>(this, "Выбрать DOCX…");
    fileLayout->addWidget(fileEdit_, 1);
    fileLayout->addWidget(browseButton);
    connect(browseButton, &QPushButton::clicked, this, &SubmissionDialog::chooseFile);

    auto formOwner = std::make_unique<QFormLayout>();
    auto* form = formOwner.get();
    form->addRow("Фамилия:", lastNameEdit_);
    form->addRow("Имя:", firstNameEdit_);
    form->addRow("Отчество:", middleNameEdit_);
    form->addRow("Email:", emailEdit_);
    form->addRow("Телефон:", phoneEdit_);
    form->addRow("Название произведения:", titleEdit_);
    form->addRow("Жанр (введите свой):", genreEdit_);
    form->addRow("Документ:", fileRow);

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Отправить");
    connect(buttons, &QDialogButtonBox::accepted, this, &SubmissionDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addLayout(form);
    formOwner.release();
    layout->addWidget(buttons);
    setMinimumWidth(520);
}

void SubmissionDialog::chooseFile() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Выберите произведение", {}, "Документы Word (*.docx)");
    if (!path.isEmpty()) fileEdit_->setText(path);
}

QString SubmissionDialog::lastName() const { return lastNameEdit_->text().trimmed(); }
QString SubmissionDialog::firstName() const { return firstNameEdit_->text().trimmed(); }
QString SubmissionDialog::middleName() const { return middleNameEdit_->text().trimmed(); }
QString SubmissionDialog::email() const { return emailEdit_->text().trimmed(); }
QString SubmissionDialog::phone() const { return phoneEdit_->text().trimmed(); }
QString SubmissionDialog::title() const { return titleEdit_->text().trimmed(); }
QString SubmissionDialog::genre() const { return genreEdit_->text().trimmed(); }
QString SubmissionDialog::filePath() const { return fileEdit_->text().trimmed(); }

void SubmissionDialog::validate() const {
    const char* const nameHint = " (только буквы, пробел, дефис)";
    if (!util::isValidName(lastName().toStdString()))
        throw InvalidInputException(std::string("Фамилия") + nameHint);
    if (!util::isValidName(firstName().toStdString()))
        throw InvalidInputException(std::string("Имя") + nameHint);
    if (!util::isValidName(middleName().toStdString()))
        throw InvalidInputException(std::string("Отчество") + nameHint);

    if (!InputRules::isValidEmail(email()))
        throw InvalidInputException("Email (пример: name@example.by)");
    if (!InputRules::isValidPhone(phone()))
        throw InvalidInputException("Телефон (например: +375 29 123-45-67)");
    if (!InputRules::isValidTitle(title()))
        throw InvalidInputException("название произведения");
    if (!util::isValidName(genre().toStdString()))
        throw InvalidInputException("жанр (введите название буквами)");
    if (filePath().isEmpty() || QFileInfo(filePath()).suffix().compare("docx", Qt::CaseInsensitive) != 0)
        throw InvalidInputException("документ DOCX");
}

void SubmissionDialog::accept() {
    try {
        validate();
        QDialog::accept();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Проверьте данные", QString::fromStdString(e.what()));
    }
}
