#include "gui/headers/PrintRequestTableModel.h"
#include <QColor>
#include "core/headers/Utils.h"
#include "core/headers/exceptions/ObjectNotFoundException.h"

PrintRequestTableModel::PrintRequestTableModel(const PublishingHouse& house, QObject* parent)
    : QAbstractTableModel(parent), house_(house), visible_(house.printRequests().getAll()) {}

int PrintRequestTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(visible_.size());
}

int PrintRequestTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

namespace {
QColor statusColor(PrintStatus s) {
    using enum PrintStatus;
    switch (s) {
        case New:       return QColor(0x6B, 0x5B, 0x4B);
        case Approved:  return QColor(0x1F, 0x4E, 0x79);
        case Printing:  return QColor(0x7A, 0x1F, 0x2B);
        case Binding:   return QColor(0x8A, 0x5A, 0x00);
        case Ready:     return QColor(0x2E, 0x6B, 0x34);
        case Delivered: return QColor(0x1B, 0x5E, 0x20);
        case Cancelled: return QColor(0x8A, 0x8A, 0x8A);
            default: break;
    }
    return QColor();
}
}

QVariant PrintRequestTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(visible_.size())) return {};
    const PrintRequest& r = *visible_[index.row()];
    if (role == Qt::UserRole) return r.getId();
    if (role == Qt::UserRole + 1) return r.progressPercent();
    const bool overdue = r.isActive() && r.getPlannedDate() < util::todayIso();
    if (role == Qt::ForegroundRole) {
        if (index.column() == ColStatus) return statusColor(r.getStatus());
        if (index.column() == ColPlanned && overdue) return QColor(0xB0, 0x1E, 0x1E);
        return {};
    }
    if (role != Qt::DisplayRole) return {};

    auto shopOf = [&]() -> const PrintShop* {
        try { return house_.printShops().findById(r.getShopId()).get(); }
        catch (const ObjectNotFoundException&) { return nullptr; }
    };
    switch (index.column()) {
        case ColId: return r.getId();
        case ColPublication:
            try { return QString::fromStdString(house_.publications().findById(r.getPublicationId())->getTitle()); }
            catch (const ObjectNotFoundException&) { return QString("—"); }
        case ColCopies: return QString::number(r.getCopies());
        case ColBinding: return QString::fromUtf8(toString(r.getBinding()));
        case ColShop: {
            const PrintShop* shop = shopOf();
            return shop ? QString::fromStdString(shop->getName()) : QString("—");
        }
        case ColStatus: return QString::fromUtf8(toString(r.getStatus()));
        case ColProgress: return QString::number(r.progressPercent()) + " %";
        case ColPrinted:
            return QString("%1 из %2").arg(r.getPrintedPages()).arg(r.totalPages());
        case ColEstimate: {
            const PrintShop* shop = shopOf();
            return shop ? QString::number(r.estimate(*shop), 'f', 2) : QString("—");
        }
        case ColSpent: {
            const PrintShop* shop = shopOf();
            return shop ? QString::number(r.spent(*shop), 'f', 2) : QString("—");
        }
        case ColPlanned:
            return QString::fromStdString(util::isoToRu(r.getPlannedDate())) + (overdue ? " (просрочено)" : "");
            default: break;
    }
    return {};                                                                     
}

QVariant PrintRequestTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    switch (section) {
        case ColId: return QString("№");
        case ColPublication: return QString("Издание");
        case ColCopies: return QString("Тираж");
        case ColBinding: return QString("Переплёт");
        case ColShop: return QString("Типография");
        case ColStatus: return QString("Статус");
        case ColProgress: return QString("Ход печати");
        case ColPrinted: return QString("Напечатано, стр.");
        case ColEstimate: return QString("Смета, BYN");
        case ColSpent: return QString("Затрачено, BYN");
        case ColPlanned: return QString("Срок");
            default: break;
    }
    return {};
}

void PrintRequestTableModel::refresh() {
    beginResetModel();
    visible_ = house_.printRequests().getAll();
    endResetModel();
}

void PrintRequestTableModel::showOnly(const std::vector<PrintRequestPtr>& items) {
    beginResetModel();
    visible_ = items;
    endResetModel();
}
