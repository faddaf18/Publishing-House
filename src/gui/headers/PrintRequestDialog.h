#pragma once
#include <QDialog>
#include <string>
#include "core/headers/PrintRequest.h"
#include "core/headers/PublishingHouse.h"

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QSpinBox;

                                                                                            
                                                                                                   
                                                                
class PrintRequestDialog : public QDialog {
    Q_OBJECT
    const PublishingHouse& house_;
    bool editMode_;
    QFormLayout* form_;
    QComboBox* publicationBox_;
    QComboBox* shopBox_;
    QSpinBox* copiesSpin_;
    QComboBox* bindingBox_;
    QComboBox* priorityBox_;
    QComboBox* statusBox_;
    QDoubleSpinBox* printedSpin_;
    QDoubleSpinBox* extraSpin_;
    QDateEdit* createdEdit_;
    QDateEdit* plannedEdit_;
    QComboBox* creatorBox_;
    QLineEdit* noteEdit_;
    QLabel* summary_;

    void setRowVisible(QWidget* field, bool visible) const;
    void updateSummary();
public:
                                                       
    explicit PrintRequestDialog(const PublishingHouse& house, QWidget* parent = nullptr,
                       const PrintRequest* existing = nullptr);

    void selectPublication(int publicationId);                                                     

    int publicationId() const;
    int shopId() const;
    long long copies() const;
    BindingType binding() const;
    PrintPriority priority() const;
    double extraCosts() const;
    std::string note() const;
    PrintRequestData data() const;                                     
    void accept() override;
};
