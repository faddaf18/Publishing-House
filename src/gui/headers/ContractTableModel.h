#pragma once
#include <utility>
#include <QAbstractTableModel>
#include <vector>
#include "core/headers/Contract.h"
#include "core/headers/Employee.h"
#include "core/headers/EnumUtils.h"
#include "core/headers/Repository.h"

                                                                                              
                                    
class ContractTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum class Mode { All, Mine };
    enum class Column { Delete, Id, Author, Publication, Royalty, SignDate, Expiry,
                  Status, Employee, Signatures, Edit };
    static constexpr int ColDelete = util::toUnderlying(Column::Delete);
    static constexpr int ColId = util::toUnderlying(Column::Id);
    static constexpr int ColAuthor = util::toUnderlying(Column::Author);
    static constexpr int ColPublication = util::toUnderlying(Column::Publication);
    static constexpr int ColRoyalty = util::toUnderlying(Column::Royalty);
    static constexpr int ColSignDate = util::toUnderlying(Column::SignDate);
    static constexpr int ColExpiry = util::toUnderlying(Column::Expiry);
    static constexpr int ColStatus = util::toUnderlying(Column::Status);
    static constexpr int ColEmployee = util::toUnderlying(Column::Employee);
    static constexpr int ColSignatures = util::toUnderlying(Column::Signatures);
    static constexpr int ColEdit = util::toUnderlying(Column::Edit);

private:
    const Repository<Contract>& repo_;
    const Repository<Employee>& employees_;
    Mode mode_;
    int employeeId_ = 0;
    std::vector<ContractPtr> visible_;
    std::vector<int> columns_;

public:
    ContractTableModel(const Repository<Contract>& repo, const Repository<Employee>& employees,
                       Mode mode = Mode::All, QObject* parent = nullptr);

    int columnOf(int column) const;                                            
    void setEmployeeId(int employeeId);                                                 

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};
