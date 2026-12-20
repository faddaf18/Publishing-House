#pragma once
#include <utility>
#include <QAbstractTableModel>
#include "core/PrintRequest.h"
#include "core/PrintShop.h"
#include "core/Repository.h"

class PrintShopTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<PrintShop>& repo_;
    const Repository<PrintRequest>& requests_;                                    
public:
    enum class Column { ColDelete = 0, ColId, ColName, ColCity, ColAddress, ColPrice, ColSetup, ColUsage, ColEdit,
                  ColumnCountValue };
    static constexpr int ColDelete = static_cast<int>(Column::ColDelete);
    static constexpr int ColId = static_cast<int>(Column::ColId);
    static constexpr int ColName = static_cast<int>(Column::ColName);
    static constexpr int ColCity = static_cast<int>(Column::ColCity);
    static constexpr int ColAddress = static_cast<int>(Column::ColAddress);
    static constexpr int ColPrice = static_cast<int>(Column::ColPrice);
    static constexpr int ColSetup = static_cast<int>(Column::ColSetup);
    static constexpr int ColUsage = static_cast<int>(Column::ColUsage);
    static constexpr int ColEdit = static_cast<int>(Column::ColEdit);
    static constexpr int ColumnCount = static_cast<int>(Column::ColumnCountValue);

    PrintShopTableModel(const Repository<PrintShop>& repo, const Repository<PrintRequest>& requests,
                        QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};
