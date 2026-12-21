#include "gui/headers/LoginDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include "gui/headers/InputRules.h"
#include "gui/headers/RegisterDialog.h"
#include "core/headers/exceptions/PublishingException.h"

LoginDialog::LoginDialog(PublishingHouse& house, std::function<void()> persist, const QString& lastLogin,
                         QWidget* parent)
    : QDialog(parent), house_(house), persist_(std::move(persist)),
      loginEdit_(makeQtOwned<QLineEdit>(this, lastLogin)), passwordEdit_(makeQtOwned<QLineEdit>(this)) {
    setWindowTitle("Вход в систему");

    auto* title = makeQtOwned<QLabel>(this, "Книжное издательство");
    title->setObjectName("brand");                                           
    title->setAlignment(Qt::AlignCenter);

    InputRules::loginField(loginEdit_);
    loginEdit_->setPlaceholderText("Например: ivanova или Иванова");
    passwordEdit_->setEchoMode(QLineEdit::Password);
    passwordEdit_->setMaxLength(50);

    auto form = std::make_unique<QFormLayout>();
    form->addRow("Логин:", loginEdit_);
    form->addRow("Пароль:", passwordEdit_);

    auto* hint = makeQtOwned<QLabel>(this,
        "Демо-доступ: admin / admin123 (главный администратор).\n"
        "Обычный пользователь: ivanova / 1111.\n"
        "Дополнительные демонстрационные аккаунты: petrov / 2222, sidorova / 3333.");
    hint->setStyleSheet("color: #6B5B4B;");
    hint->setWordWrap(true);

    auto* loginBtn = makeQtOwned<QPushButton>(this, "Войти");
    loginBtn->setDefault(true);
    loginBtn->setProperty("primary", true);
    auto* registerBtn = makeQtOwned<QPushButton>(this, "Регистрация");
    auto* exitBtn = makeQtOwned<QPushButton>(this, "Выход");
    connect(loginBtn, &QPushButton::clicked, this, &LoginDialog::accept);
    connect(registerBtn, &QPushButton::clicked, this, [this] {
        RegisterDialog dialog(house_, persist_, this);
        if (dialog.exec() != QDialog::Accepted) return;
        if (dialog.employee()) {
            loginEdit_->setText(QString::fromStdString(dialog.employee()->getLogin()));
            passwordEdit_->setFocus();
        }
        QMessageBox::information(this, "Регистрация завершена",
            "Учётная запись создана. Теперь можно сразу войти как обычный пользователь.");
    });
    connect(exitBtn, &QPushButton::clicked, this, &QDialog::reject);

    auto buttons = std::make_unique<QHBoxLayout>();
    buttons->addWidget(loginBtn);
    buttons->addWidget(registerBtn);
    buttons->addStretch();
    buttons->addWidget(exitBtn);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addWidget(title);
    layout->addSpacing(8);
    layout->addLayout(form.get());
    form.release();
    layout->addWidget(hint);
    layout->addSpacing(6);
    layout->addLayout(buttons.get());
    buttons.release();
    setMinimumWidth(520);

    (lastLogin.isEmpty() ? loginEdit_ : passwordEdit_)->setFocus();
}

void LoginDialog::accept() {
    const std::string login = loginEdit_->text().trimmed().toStdString();
    const std::string password = passwordEdit_->text().toStdString();
    if (login.empty() || password.empty()) {
        QMessageBox::warning(this, "Вход", "Введите логин и пароль.");
        return;
    }
    try {
        employee_ = house_.authenticate(login, password);
        guest_ = false;
        QDialog::accept();
    } catch (const PublishingException& e) {
        QMessageBox::warning(this, "Вход", QString::fromStdString(e.what()));
        passwordEdit_->clear();
        passwordEdit_->setFocus();
    }
}
