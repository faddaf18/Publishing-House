#pragma once
#include <QDialog>
#include <QString>
#include <string>

class SignatureCanvas;

// Окно подписания договора: подпись автора и подпись представителя издательства
// рисуются от руки прямо в окне. В режиме «только просмотр» подписи можно лишь посмотреть.
class SignatureDialog : public QDialog {
    Q_OBJECT
    SignatureCanvas* authorCanvas_;
    SignatureCanvas* employeeCanvas_;
public:
    SignatureDialog(const QString& contractTitle, const QString& authorName,
                    const QString& employeeName, const std::string& authorPng,
                    const std::string& employeePng, bool readOnly, QWidget* parent = nullptr);

    std::string authorPng() const;     // пусто — подписи нет
    std::string employeePng() const;
};
