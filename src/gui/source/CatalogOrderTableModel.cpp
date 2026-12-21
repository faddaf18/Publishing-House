#include "gui/headers/CatalogOrderTableModel.h"
#include <QColor>
#include "core/headers/Utils.h"
#include "core/headers/exceptions/ObjectNotFoundException.h"

CatalogOrderTableModel::CatalogOrderTableModel(const PublishingHouse& house, QObject* parent)
    : QAbstractTableModel(parent), house_(house) {}

void CatalogOrderTableModel::setPublicationId(int publicationId) {
    publicationId_ = publicationId;
    refresh();
}

void CatalogOrderTableModel::refresh() {
    beginResetModel();
    visible_.clear();
    if (publicationId_ != 0) visible_ = house_.ordersOf(publicationId_);
    endResetModel();
}

int CatalogOrderTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(visible_.size());
}

int CatalogOrderTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant CatalogOrderTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(visible_.size())) return {};
    const CatalogOrder& o = *visible_[index.row()];
    if (role == Qt::UserRole) return o.getId();
    if (role == Qt::ForegroundRole && index.column() == ColStatus) {
        using enum OrderStatus;
        switch (o.getStatus()) {
            case New:       return QColor(0x6B, 0x5B, 0x4B);
            case Paid:      return QColor(0x1F, 0x4E, 0x79);
            case Shipped:   return QColor(0x2E, 0x6B, 0x34);
            case Cancelled: return QColor(0x8A, 0x8A, 0x8A);
                default: break;
    }
    }
    if (role != Qt::DisplayRole) return {};
    switch (index.column()) {
        case ColId: return o.getId();
        case ColCustomer: return QString::fromStdString(o.getCustomer());
        case ColQuantity: return o.getQuantity();
        case ColPrice: return QString::number(o.getUnitPrice(), 'f', 2);
        case ColTotal: return QString::number(o.total(), 'f', 2);
        case ColDate: return QString::fromStdString(util::isoToRu(o.getDate()));
        case ColStatus: return QString::fromUtf8(toString(o.getStatus()));
        case ColEmployee:
            if (o.getEmployeeId() == 0) return QString("—");
            try { return QString::fromStdString(house_.employees().findById(o.getEmployeeId())->getFullName()); }
            catch (const ObjectNotFoundException&) { return QString("—"); }
            default: break;
    }
    return {};                                   
}

QVariant CatalogOrderTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    switch (section) {
        case ColId: return QString("№");
        case ColCustomer: return QString("Покупатель");
        case ColQuantity: return QString("Экз.");
        case ColPrice: return QString("Цена, BYN");
        case ColTotal: return QString("Сумма, BYN");
        case ColDate: return QString("Дата");
        case ColStatus: return QString("Статус");
        case ColEmployee: return QString("Оформил");
            default: break;
    }
    return {};
}
