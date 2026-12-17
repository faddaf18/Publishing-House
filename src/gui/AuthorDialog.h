#pragma once
#include <QDialog>
#include "core/Author.h"

class QLineEdit;

class AuthorDialog : public QDialog {
    Q_OBJECT
    QLineEdit* lastNameEdit_;
    QLineEdit* firstNameEdit_;
    QLineEdit* middleNameEdit_;
    QLineEdit* emailEdit_;
    QLineEdit* phoneEdit_;
    void validate();   // бросает InvalidInputException
public:
    // existing != nullptr — режим изменения: поля заполняются данными автора
    explicit AuthorDialog(QWidget* parent = nullptr, const Author* existing = nullptr);
    Author getAuthor() const;   // id = 0, настоящий id выдаёт PublishingHouse
    void accept() override;
};
