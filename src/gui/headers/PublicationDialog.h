#pragma once
#include <QDialog>
#include <QString>
#include "core/headers/Author.h"
#include "core/headers/Genre.h"
#include "core/headers/Publication.h"
#include "core/headers/Repository.h"

class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLineEdit;
class QSpinBox;

class PublicationDialog : public QDialog {
    Q_OBJECT
    QFormLayout* form_;
    QComboBox* typeBox_;
    QLineEdit* titleEdit_;
    QComboBox* genreBox_;                                                        
    QSpinBox* yearSpin_;
    QComboBox* authorBox_;
                          
    QSpinBox* pagesSpin_;
    QComboBox* coverBox_;
    QSpinBox* printRunSpin_;
                             
    QDoubleSpinBox* fileSizeSpin_;
    QComboBox* formatBox_;
    QLineEdit* docxEdit_;
    bool isEditing_ = false;

    void setRowVisible(QWidget* field, bool visible) const;
    void updateTypeFields();
    void chooseDocx();
    void validate() const;                                   
public:
                                                                                                             
    PublicationDialog(const Repository<Author>& authors, const Repository<Genre>& genres,
                      QWidget* parent = nullptr, const Publication* existing = nullptr);
    PublicationPtr getPublication() const;
    QString docxPath() const;
    void accept() override;
};
