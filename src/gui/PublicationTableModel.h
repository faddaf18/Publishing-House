#pragma once
#include <QAbstractTableModel>
#include <vector>
#include "core/Author.h"
#include "core/Publication.h"
#include "core/Repository.h"

class PublicationTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<Publication>& repo_;
    const Repository<Author>& authors_;                                        
    std::vector<PublicationPtr> visible_;                                                
public:
    enum Column { ColDelete = 0, ColId, ColType, ColTitle, ColGenre, ColYear, ColAuthor, ColCost,
                  ColDays, ColEdit, ColumnCount };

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
