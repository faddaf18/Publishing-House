#pragma once
#include <QAbstractTableModel>
#include <vector>
#include "core/Contract.h"
#include "core/Employee.h"
#include "core/Repository.h"

// Одна модель для двух таблиц: «Договоры» (все, с кнопками) и «Мои договоры» (только договоры
// вошедшего сотрудника, без кнопок)
class ContractTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Mode { All, Mine };
    enum Column { ColDelete, ColId, ColAuthor, ColPublication, ColRoyalty, ColSignDate, ColExpiry,
                  ColStatus, ColEmployee, ColSignatures, ColEdit };

private:
    const Repository<Contract>& repo_;
    const Repository<Employee>& employees_;
    Mode mode_;
    int employeeId_ = 0;
    std::vector<ContractPtr> visible_;
    std::vector<Column> columns_;

public:
    ContractTableModel(const Repository<Contract>& repo, const Repository<Employee>& employees,
                       Mode mode = All, QObject* parent = nullptr);

    int columnOf(Column column) const;       // номер столбца в этой модели или -1
    void setEmployeeId(int employeeId);      // для режима Mine; сразу обновляет таблицу

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};
