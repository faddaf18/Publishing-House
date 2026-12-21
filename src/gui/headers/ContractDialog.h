#pragma once
#include <QDialog>
#include <string>
#include "core/headers/Author.h"
#include "core/headers/Contract.h"
#include "core/headers/Publication.h"
#include "core/headers/Repository.h"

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

    void fillPublications();                               
    void validate() const;                                           
public:
                                                                                       
    ContractDialog(const Repository<Author>& authors,
                   const Repository<Publication>& publications, QWidget* parent = nullptr,
                   const Contract* existing = nullptr);

    int authorId() const;
    int publicationId() const;
    double royaltyPercent() const;
    std::string signDate() const;                  
    std::string expiryDate() const;                
    void accept() override;
};
