#pragma once
#include "core/headers/EnumUtils.h"
#include <utility>
#include <QAbstractTableModel>
#include <vector>
#include "core/headers/CatalogOrder.h"
#include "core/headers/PublishingHouse.h"

                                        
class CatalogOrderTableModel : public QAbstractTableModel {
    Q_OBJECT
    const PublishingHouse& house_;
    int publicationId_ = 0;
    std::vector<CatalogOrderPtr> visible_;
public:
    enum class Column { Delete = 0, Id, Customer, Quantity, Price, Total, Date, Status,
                  Employee, Count };
    static constexpr int ColDelete = util::toUnderlying(Column::Delete);
    static constexpr int ColId = util::toUnderlying(Column::Id);
    static constexpr int ColCustomer = util::toUnderlying(Column::Customer);
    static constexpr int ColQuantity = util::toUnderlying(Column::Quantity);
    static constexpr int ColPrice = util::toUnderlying(Column::Price);
    static constexpr int ColTotal = util::toUnderlying(Column::Total);
    static constexpr int ColDate = util::toUnderlying(Column::Date);
    static constexpr int ColStatus = util::toUnderlying(Column::Status);
    static constexpr int ColEmployee = util::toUnderlying(Column::Employee);
    static constexpr int ColumnCount = util::toUnderlying(Column::Count);

    explicit CatalogOrderTableModel(const PublishingHouse& house, QObject* parent = nullptr);

    void setPublicationId(int publicationId);                              
    void refresh();

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
};
