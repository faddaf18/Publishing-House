#include "gui/headers/RegisterDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include "gui/headers/InputRules.h"
#include "core/headers/exceptions/PublishingException.h"

RegisterDialog::RegisterDialog(PublishingHouse& house, std::function<void()> persist, QWidget* parent)
    : QDialog(parent), house_(house), persist_(std::move(persist)),
      lastEdit_(makeQtOwned<QLineEdit>(this)), firstEdit_(makeQtOwned<QLineEdit>(this)),
      middleEdit_(makeQtOwned<QLineEdit>(this)), loginEdit_(makeQtOwned<QLineEdit>(this)),
      passwordEdit_(makeQtOwned<QLineEdit>(this)), password2Edit_(makeQtOwned<QLineEdit>(this)) {
    setWindowTitle("Регистрация пользователя");

    InputRules::nameField(lastEdit_);
    InputRules::nameField(firstEdit_);
    InputRules::nameField(middleEdit_);
    lastEdit_->setPlaceholderText("Иванова");
    firstEdit_->setPlaceholderText("Мария");
    middleEdit_->setPlaceholderText("Сергеевна (если есть)");
    InputRules::loginField(loginEdit_);
    loginEdit_->setPlaceholderText("буквы любого алфавита и цифры, не короче 3 символов");
    passwordEdit_->setEchoMode(QLineEdit::Password);
    passwordEdit_->setMaxLength(50);
    password2Edit_->setEchoMode(QLineEdit::Password);
    password2Edit_->setMaxLength(50);

    auto formOwner = std::make_unique<QFormLayout>();
    auto* form = formOwner.get();
    form->addRow("Фамилия:", lastEdit_);
    form->addRow("Имя:", firstEdit_);
    form->addRow("Отчество:", middleEdit_);
    form->addRow("Логин:", loginEdit_);
    form->addRow("Пароль:", passwordEdit_);
    form->addRow("Повторите пароль:", password2Edit_);

    auto* hint = makeQtOwned<QLabel>(this, "Пароль: не короче 6 символов, должны быть и буквы, и цифры.\n"
                            "После регистрации вы сразу сможете войти как обычный пользователь и просматривать каталог или предлагать произведения.");
    hint->setStyleSheet("color: #6B5B4B;");

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Зарегистрироваться");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, this, &RegisterDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addLayout(form);
    formOwner.release();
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
