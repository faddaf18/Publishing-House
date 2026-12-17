#pragma once
#include <QDialog>
#include <string>

class QLabel;
class QLineEdit;
class QSpinBox;

// Заказ экземпляров из каталога: покупатель и количество (не больше, чем есть на складе)
class CatalogOrderDialog : public QDialog {
    Q_OBJECT
    double price_;
    QLineEdit* customerEdit_;
    QSpinBox* quantitySpin_;
    QLabel* totalLabel_;
    void updateTotal();
public:
    CatalogOrderDialog(const QString& title, long long available, double price, QWidget* parent = nullptr);
    std::string customer() const;
    void setCustomer(const QString& name);
    int quantity() const;
    void accept() override;
};
