#include "gui/headers/PublicationTableModel.h"
#include "core/headers/PrintBook.h"
#include "core/headers/exceptions/ObjectNotFoundException.h"

PublicationTableModel::PublicationTableModel(const Repository<Publication>& repo,
                                             const Repository<Author>& authors, QObject* parent)
    : QAbstractTableModel(parent), repo_(repo), authors_(authors), visible_(repo.getAll()) {}

int PublicationTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(visible_.size());
}

int PublicationTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant PublicationTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(visible_.size())) return {};
    const Publication& p = *visible_[index.row()];
    if (role == Qt::UserRole) return p.getId();
    if (role != Qt::DisplayRole) return {};
    switch (index.column()) {
        case ColId: return p.getId();
        case ColType: return p.typeName() == "PrintBook" ? QString("Печатная") : QString("Электронная");
        case ColTitle: return QString::fromStdString(p.getTitle());
        case ColGenre: return QString::fromStdString(p.getGenre());
        case ColYear: return p.getYear() == 0 ? QVariant(QString()) : QVariant(p.getYear());
        case ColAuthor:
            try {
                return QString::fromStdString(authors_.findById(p.getAuthorId())->getFullName());
            } catch (const ObjectNotFoundException&) {
                return QString("—");
            }
        case ColCost:
            if (const auto* book = dynamic_cast<const PrintBook*>(&p);
                book && (book->getPageCount() == 0 || book->getPrintRun() == 0))
                return QString("Неизвестно");
            return p.getYear() == 0 ? QVariant(QString("Неизвестно"))
                                    : QVariant(QString::number(p.calculateCost(), 'f', 2));
        case ColDays:
            if (const auto* book = dynamic_cast<const PrintBook*>(&p);
                book && (book->getPageCount() == 0 || book->getPrintRun() == 0))
                return QString("Неизвестно");
            return p.getYear() == 0 ? QVariant(QString("Неизвестно"))
                                    : QVariant(p.productionDays());
            default: break;
    }
    return {};                                   
}

QVariant PublicationTableModel::headerData(int section, Qt::Orientation orientation,
                                           int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    switch (section) {
        case ColId: return "ID";
        case ColType: return QString("Тип");
        case ColTitle: return QString("Название");
        case ColGenre: return QString("Жанр");
        case ColYear: return QString("Год");
        case ColAuthor: return QString("Автор");
        case ColCost: return QString("Себестоимость, BYN");
        case ColDays: return QString("Срок, дн.");
            default: break;
    }
    return {};
}

void PublicationTableModel::refresh() {
    beginResetModel();
    visible_ = repo_.getAll();
    endResetModel();
}

void PublicationTableModel::showOnly(const std::vector<PublicationPtr>& items) {
    beginResetModel();
    visible_ = items;
    endResetModel();
}
