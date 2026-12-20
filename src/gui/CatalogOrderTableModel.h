#pragma once
#include <utility>
#include <QAbstractTableModel>
#include <vector>
#include "core/CatalogOrder.h"
#include "core/PublishingHouse.h"

                                        
class CatalogOrderTableModel : public QAbstractTableModel {
    Q_OBJECT
    const PublishingHouse& house_;
    int publicationId_ = 0;
    std::vector<CatalogOrderPtr> visible_;
public:
    enum class Column { ColDelete = 0, ColId, ColCustomer, ColQuantity, ColPrice, ColTotal, ColDate, ColStatus,
                  ColEmployee, ColumnCountValue };
    static constexpr int ColDelete = static_cast<int>(Column::ColDelete);
    static constexpr int ColId = static_cast<int>(Column::ColId);
    static constexpr int ColCustomer = static_cast<int>(Column::ColCustomer);
    static constexpr int ColQuantity = static_cast<int>(Column::ColQuantity);
    static constexpr int ColPrice = static_cast<int>(Column::ColPrice);
    static constexpr int ColTotal = static_cast<int>(Column::ColTotal);
    static constexpr int ColDate = static_cast<int>(Column::ColDate);
    static constexpr int ColStatus = static_cast<int>(Column::ColStatus);
    static constexpr int ColEmployee = static_cast<int>(Column::ColEmployee);
    static constexpr int ColumnCount = static_cast<int>(Column::ColumnCountValue);

    explicit CatalogOrderTableModel(const PublishingHouse& house, QObject* parent = nullptr);

    void setPublicationId(int publicationId);                              
    void refresh();

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
};
