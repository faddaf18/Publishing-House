#pragma once
#include <QDialog>
#include <QString>
#include <string>

class SignatureCanvas;

                                                                                
                                                                                           
class SignatureDialog : public QDialog {
    Q_OBJECT
    SignatureCanvas* authorCanvas_;
    SignatureCanvas* employeeCanvas_;
public:
    SignatureDialog(const QString& contractTitle, const QString& authorName,
                    const QString& employeeName, const std::string& authorPng,
                    const std::string& employeePng, bool readOnly, QWidget* parent = nullptr);

    std::string authorPng() const;                           
    std::string employeePng() const;
};
