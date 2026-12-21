#include "gui/headers/GenreDialog.h"
#include "gui/headers/QtOwnership.h"
#include <memory>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QVBoxLayout>
#include "gui/headers/InputRules.h"
#include "core/headers/Utils.h"
#include "core/headers/exceptions/InvalidInputException.h"

GenreDialog::GenreDialog(const QString& title, const QString& initialName, QWidget* parent)
    : QDialog(parent), nameEdit_(makeQtOwned<QLineEdit>(this, initialName)) {
    setWindowTitle(title);
    InputRules::nameField(nameEdit_);
    nameEdit_->setPlaceholderText("Например: Приключения");

    auto form = std::make_unique<QFormLayout>();
    form->addRow("Название жанра:", nameEdit_);

    auto* buttons = makeQtOwned<QDialogButtonBox>(this, QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &GenreDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = makeQtOwned<QVBoxLayout>(this);
    layout->addLayout(form.get());
    form.release();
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
