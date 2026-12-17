#include "RegisterDialog.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include "InputRules.h"
#include "core/Exceptions.h"

RegisterDialog::RegisterDialog(PublishingHouse& house, std::function<void()> persist, QWidget* parent)
    : QDialog(parent), house_(house), persist_(std::move(persist)) {
    setWindowTitle("Регистрация пользователя");

    lastEdit_ = new QLineEdit;
    firstEdit_ = new QLineEdit;
    middleEdit_ = new QLineEdit;
    InputRules::nameField(lastEdit_);
    InputRules::nameField(firstEdit_);
    InputRules::nameField(middleEdit_);
    lastEdit_->setPlaceholderText("Иванова");
    firstEdit_->setPlaceholderText("Мария");
    middleEdit_->setPlaceholderText("Сергеевна (если есть)");
    loginEdit_ = new QLineEdit;
    InputRules::loginField(loginEdit_);
    loginEdit_->setPlaceholderText("буквы любого алфавита и цифры, не короче 3 символов");
    passwordEdit_ = new QLineEdit;
    passwordEdit_->setEchoMode(QLineEdit::Password);
    passwordEdit_->setMaxLength(50);
    password2Edit_ = new QLineEdit;
    password2Edit_->setEchoMode(QLineEdit::Password);
    password2Edit_->setMaxLength(50);

    auto* form = new QFormLayout;
    form->addRow("Фамилия:", lastEdit_);
    form->addRow("Имя:", firstEdit_);
    form->addRow("Отчество:", middleEdit_);
    form->addRow("Логин:", loginEdit_);
    form->addRow("Пароль:", passwordEdit_);
    form->addRow("Повторите пароль:", password2Edit_);

    auto* hint = new QLabel("Пароль: не короче 6 символов, должны быть и буквы, и цифры.\n"
                            "После регистрации вы сразу сможете войти как обычный пользователь и просматривать каталог или предлагать произведения.");
    hint->setStyleSheet("color: #6B5B4B;");

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Зарегистрироваться");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, this, &RegisterDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addWidget(buttons);
    setMinimumWidth(460);
}

void RegisterDialog::accept() {
    if (passwordEdit_->text() != password2Edit_->text()) {
        QMessageBox::warning(this, "Регистрация", "Пароли не совпадают.");
        password2Edit_->clear();
        password2Edit_->setFocus();
        return;
    }
    try {
        employee_ = house_.registerEmployee(
            lastEdit_->text().trimmed().toStdString(), firstEdit_->text().trimmed().toStdString(),
            middleEdit_->text().trimmed().toStdString(), "Гость",
            loginEdit_->text().trimmed().toStdString(), passwordEdit_->text().toStdString());
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Проверьте данные", QString::fromStdString(e.what()));
        return;
    }
    try {
        persist_();
    } catch (const PublishingException& e) {                                                      
        QMessageBox::warning(this, "Регистрация",
                             QString::fromStdString(e.what()) + "\n\nУчётная запись будет работать до закрытия программы.");
    }
    QDialog::accept();
}
