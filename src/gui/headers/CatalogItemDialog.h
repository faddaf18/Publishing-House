#pragma once
#include <QDialog>
#include <string>
#include "core/headers/CatalogItem.h"

class QDoubleSpinBox;
class QPlainTextEdit;
class QSpinBox;

                                                            
class CatalogItemDialog : public QDialog {
    Q_OBJECT
    QDoubleSpinBox* priceSpin_;
    QSpinBox* minStockSpin_;
    QPlainTextEdit* annotationEdit_;
public:
    CatalogItemDialog(const QString& title, const CatalogItem& item, QWidget* parent = nullptr);
    double price() const;
    int minStock() const;
    std::string annotation() const;                   
};
