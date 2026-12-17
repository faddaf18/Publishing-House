#pragma once
#include <QDialog>
#include <string>
#include "core/Author.h"
#include "core/Contract.h"
#include "core/Publication.h"
#include "core/Repository.h"

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;

class ContractDialog : public QDialog {
    Q_OBJECT
    const Repository<Author>& authors_;
    const Repository<Publication>& publications_;
    QComboBox* authorBox_;
    QComboBox* publicationBox_;
    QDoubleSpinBox* royaltySpin_;
    QDateEdit* signDateEdit_;
    QDateEdit* expiryDateEdit_;

    void fillPublications();   // издания выбранного автора
    void validate();           // бросает InvalidInputException
public:
    // existing != nullptr — режим изменения: поля заполняются условиями этого договора
    ContractDialog(const Repository<Author>& authors,
                   const Repository<Publication>& publications, QWidget* parent = nullptr,
                   const Contract* existing = nullptr);

    int authorId() const;
    int publicationId() const;
    double royaltyPercent() const;
    std::string signDate() const;     // yyyy-MM-dd
    std::string expiryDate() const;   // yyyy-MM-dd
    void accept() override;
};
