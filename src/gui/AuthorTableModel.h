#pragma once
#include <utility>
#include <QAbstractTableModel>
#include <vector>
#include "core/Author.h"
#include "core/Repository.h"

class AuthorTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<Author>& repo_;
    std::vector<AuthorPtr> visible_;                                        
public:
                                                                                 
    enum class Column { ColDelete = 0, ColId, ColLast, ColFirst, ColMiddle, ColEmail, ColPhone, ColEdit,
                  ColumnCountValue };
    static constexpr int ColDelete = static_cast<int>(Column::ColDelete);
    static constexpr int ColId = static_cast<int>(Column::ColId);
    static constexpr int ColLast = static_cast<int>(Column::ColLast);
    static constexpr int ColFirst = static_cast<int>(Column::ColFirst);
    static constexpr int ColMiddle = static_cast<int>(Column::ColMiddle);
    static constexpr int ColEmail = static_cast<int>(Column::ColEmail);
    static constexpr int ColPhone = static_cast<int>(Column::ColPhone);
    static constexpr int ColEdit = static_cast<int>(Column::ColEdit);
    static constexpr int ColumnCount = static_cast<int>(Column::ColumnCountValue);

    explicit AuthorTableModel(const Repository<Author>& repo, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void refresh();                                                               
    void showOnly(const std::vector<AuthorPtr>& items);                      
};
