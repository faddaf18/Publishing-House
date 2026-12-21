#pragma once
#include "core/headers/EnumUtils.h"
#include <utility>
#include <QAbstractTableModel>
#include <vector>
#include "core/headers/PrintRequest.h"
#include "core/headers/PublishingHouse.h"

class PrintRequestTableModel : public QAbstractTableModel {
    Q_OBJECT
    const PublishingHouse& house_;
    std::vector<PrintRequestPtr> visible_;                                                  
public:
    enum class Column { Delete = 0, Id, Publication, Copies, Binding, Shop, Status,
                  Progress, Printed, Estimate, Spent, Planned, Edit, Count };
    static constexpr int ColDelete = util::toUnderlying(Column::Delete);
    static constexpr int ColId = util::toUnderlying(Column::Id);
    static constexpr int ColPublication = util::toUnderlying(Column::Publication);
    static constexpr int ColCopies = util::toUnderlying(Column::Copies);
    static constexpr int ColBinding = util::toUnderlying(Column::Binding);
    static constexpr int ColShop = util::toUnderlying(Column::Shop);
    static constexpr int ColStatus = util::toUnderlying(Column::Status);
    static constexpr int ColProgress = util::toUnderlying(Column::Progress);
    static constexpr int ColPrinted = util::toUnderlying(Column::Printed);
    static constexpr int ColEstimate = util::toUnderlying(Column::Estimate);
    static constexpr int ColSpent = util::toUnderlying(Column::Spent);
    static constexpr int ColPlanned = util::toUnderlying(Column::Planned);
    static constexpr int ColEdit = util::toUnderlying(Column::Edit);
    static constexpr int ColumnCount = util::toUnderlying(Column::Count);

    explicit PrintRequestTableModel(const PublishingHouse& house, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void refresh();
    void showOnly(const std::vector<PrintRequestPtr>& items);
};
