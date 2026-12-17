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
    QComboBox* genreBox_;   // жанр только из справочника, вводить вручную нельзя
    QSpinBox* yearSpin_;
    QComboBox* authorBox_;
    // поля печатной книги
    QSpinBox* pagesSpin_;
    QComboBox* coverBox_;
    QSpinBox* printRunSpin_;
    // поля электронной книги
    QDoubleSpinBox* fileSizeSpin_;
    QComboBox* formatBox_;

    void setRowVisible(QWidget* field, bool visible);
    void updateTypeFields();
    void validate();   // бросает InvalidInputException
public:
    // existing != nullptr — режим изменения: поля заполняются данными издания, менять можно всё, включая тип
    PublicationDialog(const Repository<Author>& authors, const Repository<Genre>& genres,
                      QWidget* parent = nullptr, const Publication* existing = nullptr);
    PublicationPtr getPublication() const;   // id = 0, настоящий id выдаёт PublishingHouse
    void accept() override;
};
