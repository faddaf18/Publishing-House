#pragma once
#include <QAbstractTableModel>
#include <vector>
#include "core/Author.h"
#include "core/Repository.h"

class AuthorTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<Author>& repo_;
    std::vector<AuthorPtr> visible_;                                        
public:
                                                                                 
    enum Column { ColDelete = 0, ColId, ColLast, ColFirst, ColMiddle, ColEmail, ColPhone, ColEdit,
                  ColumnCount };

    explicit AuthorTableModel(const Repository<Author>& repo, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void refresh();                                                               
    void showOnly(const std::vector<AuthorPtr>& items);                      
};
