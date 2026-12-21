#include "gui/headers/AuthorDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QVBoxLayout>
#include "gui/headers/InputRules.h"
#include "core/headers/Utils.h"
#include "core/headers/exceptions/PublishingException.h"
#include "core/headers/exceptions/InvalidInputException.h"

AuthorDialog::AuthorDialog(QWidget* parent, const Author* existing)
    : QDialog(parent), lastNameEdit_(makeQtOwned<QLineEdit>(this)),
      firstNameEdit_(makeQtOwned<QLineEdit>(this)), middleNameEdit_(makeQtOwned<QLineEdit>(this)),
      emailEdit_(makeQtOwned<QLineEdit>(this)), phoneEdit_(makeQtOwned<QLineEdit>(this)) {
    setWindowTitle(existing ? "Изменение автора" : "Новый автор");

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
                                                                 
    connect(phoneEdit_, &QLineEdit::editingFinished, this, [this] {
        const std::string normalized = util::normalizePhone(phoneEdit_->text().toStdString());
        if (!normalized.empty()) phoneEdit_->setText(QString::fromStdString(normalized));
    });

    auto form = std::make_unique<QFormLayout>();
    form->addRow("Фамилия:", lastNameEdit_);
    form->addRow("Имя:", firstNameEdit_);
    form->addRow("Отчество:", middleNameEdit_);
    form->addRow("Email:", emailEdit_);
    form->addRow("Телефон:", phoneEdit_);

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &AuthorDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addLayout(form.get());
    form.release();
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

void AuthorDialog::validate() const {
    const char* const hint = " (только буквы, пробел, дефис)";
    if (!util::isValidName(lastNameEdit_->text().trimmed().toStdString()))
        throw InvalidInputException(std::string("Фамилия") + hint);
    if (!util::isValidName(firstNameEdit_->text().trimmed().toStdString()))
        throw InvalidInputException(std::string("Имя") + hint);
    if (const std::string middle = middleNameEdit_->text().trimmed().toStdString();
        !middle.empty() && !util::isValidName(middle))
        throw InvalidInputException(std::string("Отчество") + hint);

    if (const QString email = emailEdit_->text().trimmed();
        !email.isEmpty() && !InputRules::isValidEmail(email))
        throw InvalidInputException("Email (пример: name@example.by)");

    if (const QString phone = phoneEdit_->text().trimmed();
        !phone.isEmpty() && !InputRules::isValidPhone(phone))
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
