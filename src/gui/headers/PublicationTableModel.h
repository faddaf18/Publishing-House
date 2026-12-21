#pragma once
#include <utility>
#include <QAbstractTableModel>
#include <vector>
#include "core/headers/Author.h"
#include "core/headers/Publication.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/Repository.h"

class PublicationTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<Publication>& repo_;
    const Repository<Author>& authors_;                                        
    std::vector<PublicationPtr> visible_;                                                
public:
    enum class Column { Delete = 0, Id, Type, Title, Genre, Year, Author, Cost,
                  Days, Edit, Count };
    static constexpr int ColDelete = util::toUnderlying(Column::Delete);
    static constexpr int ColId = util::toUnderlying(Column::Id);
    static constexpr int ColType = util::toUnderlying(Column::Type);
    static constexpr int ColTitle = util::toUnderlying(Column::Title);
    static constexpr int ColGenre = util::toUnderlying(Column::Genre);
    static constexpr int ColYear = util::toUnderlying(Column::Year);
    static constexpr int ColAuthor = util::toUnderlying(Column::Author);
    static constexpr int ColCost = util::toUnderlying(Column::Cost);
    static constexpr int ColDays = util::toUnderlying(Column::Days);
    static constexpr int ColEdit = util::toUnderlying(Column::Edit);
    static constexpr int ColumnCount = util::toUnderlying(Column::Count);

    PublicationTableModel(const Repository<Publication>& repo, const Repository<Author>& authors,
                          QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void refresh();                                                                  
    void showOnly(const std::vector<PublicationPtr>& items);                     
};
