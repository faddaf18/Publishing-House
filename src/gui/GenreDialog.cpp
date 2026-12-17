#include "GenreDialog.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QVBoxLayout>
#include "InputRules.h"
#include "core/Exceptions.h"
#include "core/Utils.h"

GenreDialog::GenreDialog(const QString& title, const QString& initialName, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(title);
    nameEdit_ = new QLineEdit(initialName);
    InputRules::nameField(nameEdit_);
    nameEdit_->setPlaceholderText("Например: Приключения");

    auto* form = new QFormLayout;
    form->addRow("Название жанра:", nameEdit_);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &GenreDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);
    setMinimumWidth(360);
}

std::string GenreDialog::name() const { return nameEdit_->text().trimmed().toStdString(); }

void GenreDialog::accept() {
    if (!util::isValidName(name())) {
        QMessageBox::warning(this, "Проверьте данные",
                             QString::fromStdString(
                                 InvalidInputException("название жанра (только буквы, пробел, дефис)").what()));
        return;
    }
    QDialog::accept();
}
