#pragma once
#include <utility>
#include <QAbstractTableModel>
#include "core/headers/PrintRequest.h"
#include "core/headers/PrintShop.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/Repository.h"

class PrintShopTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<PrintShop>& repo_;
    const Repository<PrintRequest>& requests_;                                    
public:
    enum class Column { Delete = 0, Id, Name, City, Address, Price, Setup, Usage, Edit,
                  Count };
    static constexpr int ColDelete = util::toUnderlying(Column::Delete);
    static constexpr int ColId = util::toUnderlying(Column::Id);
    static constexpr int ColName = util::toUnderlying(Column::Name);
    static constexpr int ColCity = util::toUnderlying(Column::City);
    static constexpr int ColAddress = util::toUnderlying(Column::Address);
    static constexpr int ColPrice = util::toUnderlying(Column::Price);
    static constexpr int ColSetup = util::toUnderlying(Column::Setup);
    static constexpr int ColUsage = util::toUnderlying(Column::Usage);
    static constexpr int ColEdit = util::toUnderlying(Column::Edit);
    static constexpr int ColumnCount = util::toUnderlying(Column::Count);

    PrintShopTableModel(const Repository<PrintShop>& repo, const Repository<PrintRequest>& requests,
                        QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};
