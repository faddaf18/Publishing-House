#include "AuthorDialog.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QVBoxLayout>
#include "InputRules.h"
#include "core/Exceptions.h"
#include "core/Utils.h"

AuthorDialog::AuthorDialog(QWidget* parent, const Author* existing) : QDialog(parent) {
    setWindowTitle(existing ? "Изменение автора" : "Новый автор");
    lastNameEdit_ = new QLineEdit;
    firstNameEdit_ = new QLineEdit;
    middleNameEdit_ = new QLineEdit;
    emailEdit_ = new QLineEdit;
    phoneEdit_ = new QLineEdit;

    InputRules::nameField(lastNameEdit_);
    InputRules::nameField(firstNameEdit_);
    InputRules::nameField(middleNameEdit_);
    InputRules::emailField(emailEdit_);
    InputRules::phoneField(phoneEdit_);

    lastNameEdit_->setPlaceholderText("Иванов");
    firstNameEdit_->setPlaceholderText("Алексей");
    middleNameEdit_->setPlaceholderText("Сергеевич (если есть)");
    emailEdit_->setPlaceholderText("name@example.by");
    phoneEdit_->setPlaceholderText("+375 29 123-45-67 (подойдёт и 80291234567)");

    if (existing) {
        lastNameEdit_->setText(QString::fromStdString(existing->getLastName()));
        firstNameEdit_->setText(QString::fromStdString(existing->getFirstName()));
        middleNameEdit_->setText(QString::fromStdString(existing->getMiddleName()));
        emailEdit_->setText(QString::fromStdString(existing->getEmail()));
        phoneEdit_->setText(QString::fromStdString(existing->getPhone()));
    }
    // номер сразу приводится к единому формату +375 29 123-45-67
    connect(phoneEdit_, &QLineEdit::editingFinished, this, [this] {
        const std::string normalized = util::normalizePhone(phoneEdit_->text().toStdString());
        if (!normalized.empty()) phoneEdit_->setText(QString::fromStdString(normalized));
    });

    auto* form = new QFormLayout;
    form->addRow("Фамилия:", lastNameEdit_);
    form->addRow("Имя:", firstNameEdit_);
    form->addRow("Отчество:", middleNameEdit_);
    form->addRow("Email:", emailEdit_);
    form->addRow("Телефон:", phoneEdit_);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &AuthorDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
    setMinimumWidth(380);
}

Author AuthorDialog::getAuthor() const {
    return Author(0, lastNameEdit_->text().trimmed().toStdString(),
                  firstNameEdit_->text().trimmed().toStdString(),
                  middleNameEdit_->text().trimmed().toStdString(),
                  emailEdit_->text().trimmed().toStdString(),
                  phoneEdit_->text().trimmed().toStdString());
}

void AuthorDialog::validate() {
    const char* hint = " (только буквы, пробел, дефис)";
    if (!util::isValidName(lastNameEdit_->text().trimmed().toStdString()))
        throw InvalidInputException(std::string("Фамилия") + hint);
    if (!util::isValidName(firstNameEdit_->text().trimmed().toStdString()))
        throw InvalidInputException(std::string("Имя") + hint);
    const std::string middle = middleNameEdit_->text().trimmed().toStdString();
    if (!middle.empty() && !util::isValidName(middle))
        throw InvalidInputException(std::string("Отчество") + hint);

    const QString email = emailEdit_->text().trimmed();
    if (!email.isEmpty() && !InputRules::isValidEmail(email))
        throw InvalidInputException("Email (пример: name@example.by)");

    const QString phone = phoneEdit_->text().trimmed();
    if (!phone.isEmpty() && !InputRules::isValidPhone(phone))
        throw InvalidInputException("Телефон (белорусский номер, например +375 29 123-45-67)");
}

void AuthorDialog::accept() {
    try {
        validate();
        QDialog::accept();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Проверьте данные", QString::fromStdString(e.what()));
    }
}
