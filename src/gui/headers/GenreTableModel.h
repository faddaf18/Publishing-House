#pragma once
#include <utility>
#include <QAbstractTableModel>
#include "core/headers/Genre.h"
#include "core/headers/Publication.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/Repository.h"

class GenreTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<Genre>& repo_;
    const Repository<Publication>& publications_;                                
public:
    enum class Column { Delete = 0, Id, Name, Usage, Edit, Count };
    static constexpr int ColDelete = util::toUnderlying(Column::Delete);
    static constexpr int ColId = util::toUnderlying(Column::Id);
    static constexpr int ColName = util::toUnderlying(Column::Name);
    static constexpr int ColUsage = util::toUnderlying(Column::Usage);
    static constexpr int ColEdit = util::toUnderlying(Column::Edit);
    static constexpr int ColumnCount = util::toUnderlying(Column::Count);

    GenreTableModel(const Repository<Genre>& repo, const Repository<Publication>& publications,
                    QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};

