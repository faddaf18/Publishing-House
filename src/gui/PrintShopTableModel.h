#pragma once
#include <QAbstractTableModel>
#include "core/PrintRequest.h"
#include "core/PrintShop.h"
#include "core/Repository.h"

class PrintShopTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<PrintShop>& repo_;
    const Repository<PrintRequest>& requests_;   // для подсчёта заявок типографии
public:
    enum Column { ColDelete = 0, ColId, ColName, ColCity, ColAddress, ColPrice, ColSetup, ColUsage, ColEdit,
                  ColumnCount };

    PrintShopTableModel(const Repository<PrintShop>& repo, const Repository<PrintRequest>& requests,
                        QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};
