#pragma once
#include <utility>
#include <QAbstractTableModel>
#include "core/Genre.h"
#include "core/Publication.h"
#include "core/Repository.h"

class GenreTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<Genre>& repo_;
    const Repository<Publication>& publications_;                                
public:
    enum class Column { ColDelete = 0, ColId, ColName, ColUsage, ColEdit, ColumnCountValue };
    static constexpr int ColDelete = static_cast<int>(Column::ColDelete);
    static constexpr int ColId = static_cast<int>(Column::ColId);
    static constexpr int ColName = static_cast<int>(Column::ColName);
    static constexpr int ColUsage = static_cast<int>(Column::ColUsage);
    static constexpr int ColEdit = static_cast<int>(Column::ColEdit);
    static constexpr int ColumnCount = static_cast<int>(Column::ColumnCountValue);

    GenreTableModel(const Repository<Genre>& repo, const Repository<Publication>& publications,
                    QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};

