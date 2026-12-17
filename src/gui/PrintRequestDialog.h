#pragma once
#include <QDialog>
#include <string>
#include "core/PrintRequest.h"
#include "core/PublishingHouse.h"

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QSpinBox;

// Создание и изменение заявки на печать. При создании задаются основные поля; при изменении
// доступны ВСЕ поля: издание, типография, тираж, переплёт, срочность, статус, ход печати, расходы,
// даты, создатель и примечание. Внизу сразу видны смета и срок.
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

    void setRowVisible(QWidget* field, bool visible);
    void updateSummary();
public:
    // existing != nullptr — режим изменения всех полей
    PrintRequestDialog(const PublishingHouse& house, QWidget* parent = nullptr,
                       const PrintRequest* existing = nullptr);

    void selectPublication(int publicationId);   // заранее выбрать издание (например, из каталога)

    int publicationId() const;
    int shopId() const;
    long long copies() const;
    BindingType binding() const;
    PrintPriority priority() const;
    double extraCosts() const;
    std::string note() const;
    PrintRequestData data() const;   // все поля (для режима изменения)
    void accept() override;
};
