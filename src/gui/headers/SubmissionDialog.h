#pragma once
#include <QDialog>
#include <QString>

class QLineEdit;
class QLabel;

class SubmissionDialog : public QDialog {
    Q_OBJECT
    QLineEdit* lastNameEdit_;
    QLineEdit* firstNameEdit_;
    QLineEdit* middleNameEdit_;
    QLineEdit* emailEdit_;
    QLineEdit* phoneEdit_;
    QLineEdit* titleEdit_;
    QLineEdit* genreEdit_;
    QLineEdit* fileEdit_;

    void chooseFile();
    void validate() const;
public:
    explicit SubmissionDialog(QWidget* parent = nullptr);

    QString lastName() const;
    QString firstName() const;
    QString middleName() const;
    QString email() const;
    QString phone() const;
    QString title() const;
    QString genre() const;
    QString filePath() const;

    void accept() override;
};
