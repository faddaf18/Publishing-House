#include "gui/headers/GenreTableModel.h"

GenreTableModel::GenreTableModel(const Repository<Genre>& repo,
                                 const Repository<Publication>& publications, QObject* parent)
    : QAbstractTableModel(parent), repo_(repo), publications_(publications) {}

int GenreTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(repo_.size());
}

int GenreTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant GenreTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(repo_.size())) return {};
    const Genre& g = *repo_.getAll()[index.row()];
    if (role == Qt::UserRole) return g.getId();
    if (role != Qt::DisplayRole) return {};
    switch (index.column()) {
        case ColId: return g.getId();
        case ColName: return QString::fromStdString(g.getName());
        case ColUsage: {
            int n = 0;
            for (const auto& p : publications_)
                if (p->getGenre() == g.getName()) ++n;
            return n;
        }
            default: break;
    }
    return {};                                   
}

QVariant GenreTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    switch (section) {
        case ColId: return "ID";
        case ColName: return QString("Название жанра");
        case ColUsage: return QString("Изданий");
            default: break;
    }
    return {};
}

void GenreTableModel::refresh() {
    beginResetModel();
    endResetModel();
}
