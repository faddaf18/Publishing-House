#pragma once
#include <QDialog>
#include <QString>
#include <functional>
#include "core/Employee.h"
#include "core/PublishingHouse.h"

class QLineEdit;

                                                                           
class LoginDialog : public QDialog {
    Q_OBJECT
    PublishingHouse& house_;
    std::function<void()> persist_;                                                     
    QLineEdit* loginEdit_;
    QLineEdit* passwordEdit_;
    EmployeePtr employee_;                                         
    bool guest_ = false;
public:
    LoginDialog(PublishingHouse& house, std::function<void()> persist, const QString& lastLogin,
                QWidget* parent = nullptr);

    EmployeePtr employee() const { return employee_; }
    bool isGuest() const { return guest_; }
    void accept() override;                    
};
