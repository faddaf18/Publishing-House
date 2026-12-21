#pragma once
#include <QDialog>
#include <functional>
#include "core/headers/Employee.h"
#include "core/headers/PublishingHouse.h"

class QLineEdit;

                                               
class RegisterDialog : public QDialog {
    Q_OBJECT
    PublishingHouse& house_;
    std::function<void()> persist_;                                                          
    EmployeePtr employee_;
    QLineEdit* lastEdit_;
    QLineEdit* firstEdit_;
    QLineEdit* middleEdit_;
    QLineEdit* loginEdit_;
    QLineEdit* passwordEdit_;
    QLineEdit* password2Edit_;
public:
    RegisterDialog(PublishingHouse& house, std::function<void()> persist, QWidget* parent = nullptr);
    EmployeePtr employee() const { return employee_; }
    void accept() override;
};
