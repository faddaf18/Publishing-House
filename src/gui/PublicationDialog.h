#pragma once
#include <QDialog>
#include "core/Author.h"
#include "core/Genre.h"
#include "core/Publication.h"
#include "core/Repository.h"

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

    void setRowVisible(QWidget* field, bool visible) const;
    void updateTypeFields();
    void validate() const;                                   
public:
                                                                                                             
    PublicationDialog(const Repository<Author>& authors, const Repository<Genre>& genres,
                      QWidget* parent = nullptr, const Publication* existing = nullptr);
    PublicationPtr getPublication() const;                                                 
    void accept() override;
};
