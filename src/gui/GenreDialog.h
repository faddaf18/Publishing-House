#pragma once
#include <QDialog>
#include <QString>
#include <string>

class QLineEdit;

// Диалог для добавления или переименования жанра
class GenreDialog : public QDialog {
    Q_OBJECT
    QLineEdit* nameEdit_;
public:
    explicit GenreDialog(const QString& title, const QString& initialName = QString(),
                         QWidget* parent = nullptr);
    std::string name() const;
    void accept() override;
};
