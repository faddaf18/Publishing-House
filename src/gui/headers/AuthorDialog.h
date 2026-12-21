#pragma once
#include <QDialog>
#include "core/headers/Author.h"

class QLineEdit;

class AuthorDialog : public QDialog {
    Q_OBJECT
    QLineEdit* lastNameEdit_;
    QLineEdit* firstNameEdit_;
    QLineEdit* middleNameEdit_;
    QLineEdit* emailEdit_;
    QLineEdit* phoneEdit_;
    void validate() const;                                   
public:
                                                                             
    explicit AuthorDialog(QWidget* parent = nullptr, const Author* existing = nullptr);
    Author getAuthor() const;                                                 
    void accept() override;
};
