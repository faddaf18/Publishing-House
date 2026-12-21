#pragma once
#include <utility>
#include <QAbstractTableModel>
#include <vector>
#include "core/headers/Author.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/Repository.h"

class AuthorTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<Author>& repo_;
    std::vector<AuthorPtr> visible_;                                        
public:
                                                                                 
    enum class Column { Delete = 0, Id, Last, First, Middle, Email, Phone, Edit,
                  Count };
    static constexpr int ColDelete = util::toUnderlying(Column::Delete);
    static constexpr int ColId = util::toUnderlying(Column::Id);
    static constexpr int ColLast = util::toUnderlying(Column::Last);
    static constexpr int ColFirst = util::toUnderlying(Column::First);
    static constexpr int ColMiddle = util::toUnderlying(Column::Middle);
    static constexpr int ColEmail = util::toUnderlying(Column::Email);
    static constexpr int ColPhone = util::toUnderlying(Column::Phone);
    static constexpr int ColEdit = util::toUnderlying(Column::Edit);
    static constexpr int ColumnCount = util::toUnderlying(Column::Count);

    explicit AuthorTableModel(const Repository<Author>& repo, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void refresh();                                                               
    void showOnly(const std::vector<AuthorPtr>& items);                      
};
