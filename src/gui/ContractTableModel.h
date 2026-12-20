#pragma once
#include <utility>
#include <QAbstractTableModel>
#include <vector>
#include "core/Contract.h"
#include "core/Employee.h"
#include "core/Repository.h"

                                                                                              
                                    
class ContractTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum class Mode { All, Mine };
    static constexpr Mode All = Mode::All;
    static constexpr Mode Mine = Mode::Mine;
    enum class Column { ColDelete, ColId, ColAuthor, ColPublication, ColRoyalty, ColSignDate, ColExpiry,
                  ColStatus, ColEmployee, ColSignatures, ColEdit };
    static constexpr int ColDelete = static_cast<int>(Column::ColDelete);
    static constexpr int ColId = static_cast<int>(Column::ColId);
    static constexpr int ColAuthor = static_cast<int>(Column::ColAuthor);
    static constexpr int ColPublication = static_cast<int>(Column::ColPublication);
    static constexpr int ColRoyalty = static_cast<int>(Column::ColRoyalty);
    static constexpr int ColSignDate = static_cast<int>(Column::ColSignDate);
    static constexpr int ColExpiry = static_cast<int>(Column::ColExpiry);
    static constexpr int ColStatus = static_cast<int>(Column::ColStatus);
    static constexpr int ColEmployee = static_cast<int>(Column::ColEmployee);
    static constexpr int ColSignatures = static_cast<int>(Column::ColSignatures);
    static constexpr int ColEdit = static_cast<int>(Column::ColEdit);

private:
    const Repository<Contract>& repo_;
    const Repository<Employee>& employees_;
    Mode mode_;
    int employeeId_ = 0;
    std::vector<ContractPtr> visible_;
    std::vector<int> columns_;

public:
    ContractTableModel(const Repository<Contract>& repo, const Repository<Employee>& employees,
                       Mode mode = All, QObject* parent = nullptr);

    int columnOf(int column) const;                                            
    void setEmployeeId(int employeeId);                                                 

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};
