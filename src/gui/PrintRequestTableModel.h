#pragma once
#include <utility>
#include <QAbstractTableModel>
#include <vector>
#include "core/PrintRequest.h"
#include "core/PublishingHouse.h"

class PrintRequestTableModel : public QAbstractTableModel {
    Q_OBJECT
    const PublishingHouse& house_;
    std::vector<PrintRequestPtr> visible_;                                                  
public:
    enum class Column { ColDelete = 0, ColId, ColPublication, ColCopies, ColBinding, ColShop, ColStatus,
                  ColProgress, ColPrinted, ColEstimate, ColSpent, ColPlanned, ColEdit, ColumnCountValue };
    static constexpr int ColDelete = static_cast<int>(Column::ColDelete);
    static constexpr int ColId = static_cast<int>(Column::ColId);
    static constexpr int ColPublication = static_cast<int>(Column::ColPublication);
    static constexpr int ColCopies = static_cast<int>(Column::ColCopies);
    static constexpr int ColBinding = static_cast<int>(Column::ColBinding);
    static constexpr int ColShop = static_cast<int>(Column::ColShop);
    static constexpr int ColStatus = static_cast<int>(Column::ColStatus);
    static constexpr int ColProgress = static_cast<int>(Column::ColProgress);
    static constexpr int ColPrinted = static_cast<int>(Column::ColPrinted);
    static constexpr int ColEstimate = static_cast<int>(Column::ColEstimate);
    static constexpr int ColSpent = static_cast<int>(Column::ColSpent);
    static constexpr int ColPlanned = static_cast<int>(Column::ColPlanned);
    static constexpr int ColEdit = static_cast<int>(Column::ColEdit);
    static constexpr int ColumnCount = static_cast<int>(Column::ColumnCountValue);

    explicit PrintRequestTableModel(const PublishingHouse& house, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void refresh();
    void showOnly(const std::vector<PrintRequestPtr>& items);
};
