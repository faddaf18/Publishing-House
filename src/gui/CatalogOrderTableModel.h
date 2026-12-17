#pragma once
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
    enum Column { ColDelete = 0, ColId, ColCustomer, ColQuantity, ColPrice, ColTotal, ColDate, ColStatus,
                  ColEmployee, ColumnCount };

    explicit CatalogOrderTableModel(const PublishingHouse& house, QObject* parent = nullptr);

    void setPublicationId(int publicationId);                              
    void refresh();

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
};
