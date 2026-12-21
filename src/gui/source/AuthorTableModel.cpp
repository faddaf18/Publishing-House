#include "gui/headers/AuthorTableModel.h"
#include "core/headers/Utils.h"

AuthorTableModel::AuthorTableModel(const Repository<Author>& repo, QObject* parent)
    : QAbstractTableModel(parent), repo_(repo), visible_(repo.getAll()) {}

int AuthorTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(visible_.size());
}

int AuthorTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant AuthorTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(visible_.size())) return {};
    const Author& a = *visible_[index.row()];
    if (role == Qt::UserRole) return a.getId();                                  
    if (role != Qt::DisplayRole) return {};
    switch (index.column()) {
        case ColId: return a.getId();
        case ColLast: return QString::fromStdString(a.getLastName());
        case ColFirst: return QString::fromStdString(a.getFirstName());
        case ColMiddle: return QString::fromStdString(a.getMiddleName());
        case ColEmail: return QString::fromStdString(a.getEmail());
        case ColPhone: return QString::fromStdString(util::formatPhone(a.getPhone()));                 
            default: break;
    }
    return {};                                   
}

QVariant AuthorTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    switch (section) {
        case ColId: return "ID";
        case ColLast: return QString("Фамилия");
        case ColFirst: return QString("Имя");
        case ColMiddle: return QString("Отчество");
        case ColEmail: return "Email";
        case ColPhone: return QString("Телефон");
            default: break;
    }
    return {};
}

void AuthorTableModel::refresh() {
    beginResetModel();
    visible_ = repo_.getAll();
    endResetModel();
}

void AuthorTableModel::showOnly(const std::vector<AuthorPtr>& items) {
    beginResetModel();
    visible_ = items;
    endResetModel();
}
