#pragma once
#include <QDialog>
#include <string>
#include "core/headers/PrintShop.h"

class QDoubleSpinBox;
class QLineEdit;

                                    
class PrintShopDialog : public QDialog {
    Q_OBJECT
    QLineEdit* nameEdit_;
    QLineEdit* cityEdit_;
    QLineEdit* addressEdit_;
    QDoubleSpinBox* priceSpin_;
    QDoubleSpinBox* setupSpin_;
public:
    explicit PrintShopDialog(QWidget* parent = nullptr, const PrintShop* existing = nullptr);
    std::string name() const;
    std::string city() const;
    std::string address() const;
    double pricePerPage() const;
    double setupFee() const;
    void accept() override;
};
