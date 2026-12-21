#include "gui/headers/PrintShopTableModel.h"

PrintShopTableModel::PrintShopTableModel(const Repository<PrintShop>& repo,
                                         const Repository<PrintRequest>& requests, QObject* parent)
    : QAbstractTableModel(parent), repo_(repo), requests_(requests) {}

int PrintShopTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(repo_.size());
}

int PrintShopTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant PrintShopTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(repo_.size())) return {};
    const PrintShop& s = *repo_.getAll()[index.row()];
    if (role == Qt::UserRole) return s.getId();
    if (role != Qt::DisplayRole) return {};
    switch (index.column()) {
        case ColId: return s.getId();
        case ColName: return QString::fromStdString(s.getName());
        case ColCity: return QString::fromStdString(s.getCity());
        case ColAddress: return QString::fromStdString(s.getAddress());
        case ColPrice: return QString::number(s.getPricePerPage(), 'f', 3);
        case ColSetup: return QString::number(s.getSetupFee(), 'f', 2);
        case ColUsage: {
            int n = 0;
            for (const auto& r : requests_) if (r->getShopId() == s.getId()) ++n;
            return n;
        }
            default: break;
    }
    return {};                                   
}

QVariant PrintShopTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    switch (section) {
        case ColId: return "ID";
        case ColName: return QString("Типография");
        case ColCity: return QString("Город");
        case ColAddress: return QString("Адрес");
        case ColPrice: return QString("Цена за стр., BYN");
        case ColSetup: return QString("Приладка, BYN");
        case ColUsage: return QString("Заявок");
            default: break;
    }
    return {};
}

void PrintShopTableModel::refresh() {
    beginResetModel();
    endResetModel();
}
