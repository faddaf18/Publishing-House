#pragma once
#include <utility>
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
    enum class Column { ColDelete = 0, ColId, ColType, ColTitle, ColGenre, ColYear, ColAuthor, ColCost,
                  ColDays, ColEdit, ColumnCountValue };
    static constexpr int ColDelete = static_cast<int>(Column::ColDelete);
    static constexpr int ColId = static_cast<int>(Column::ColId);
    static constexpr int ColType = static_cast<int>(Column::ColType);
    static constexpr int ColTitle = static_cast<int>(Column::ColTitle);
    static constexpr int ColGenre = static_cast<int>(Column::ColGenre);
    static constexpr int ColYear = static_cast<int>(Column::ColYear);
    static constexpr int ColAuthor = static_cast<int>(Column::ColAuthor);
    static constexpr int ColCost = static_cast<int>(Column::ColCost);
    static constexpr int ColDays = static_cast<int>(Column::ColDays);
    static constexpr int ColEdit = static_cast<int>(Column::ColEdit);
    static constexpr int ColumnCount = static_cast<int>(Column::ColumnCountValue);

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
