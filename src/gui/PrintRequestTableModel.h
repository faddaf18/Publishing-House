#pragma once
#include <QAbstractTableModel>
#include <vector>
#include "core/PrintRequest.h"
#include "core/PublishingHouse.h"

class PrintRequestTableModel : public QAbstractTableModel {
    Q_OBJECT
    const PublishingHouse& house_;
    std::vector<PrintRequestPtr> visible_;                                                  
public:
    enum Column { ColDelete = 0, ColId, ColPublication, ColCopies, ColBinding, ColShop, ColStatus,
                  ColProgress, ColPrinted, ColEstimate, ColSpent, ColPlanned, ColEdit, ColumnCount };

    explicit PrintRequestTableModel(const PublishingHouse& house, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void refresh();
    void showOnly(const std::vector<PrintRequestPtr>& items);
};
