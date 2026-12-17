#pragma once
#include <QAbstractTableModel>
#include "core/Genre.h"
#include "core/Publication.h"
#include "core/Repository.h"

class GenreTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<Genre>& repo_;
    const Repository<Publication>& publications_;   // для подсчёта изданий жанра
public:
    enum Column { ColDelete = 0, ColId, ColName, ColUsage, ColEdit, ColumnCount };

    GenreTableModel(const Repository<Genre>& repo, const Repository<Publication>& publications,
                    QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};
