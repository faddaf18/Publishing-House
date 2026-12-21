#include "gui/headers/ContractTableModel.h"
#include <algorithm>
#include <iterator>
#include "core/headers/Utils.h"
#include "core/headers/exceptions/ObjectNotFoundException.h"

ContractTableModel::ContractTableModel(const Repository<Contract>& repo,
                                       const Repository<Employee>& employees, Mode mode,
                                       QObject* parent)
    : QAbstractTableModel(parent), repo_(repo), employees_(employees), mode_(mode) {
    if (mode_ == Mode::All)
        columns_ = {ColDelete, ColId, ColAuthor, ColPublication, ColRoyalty, ColSignDate,
                    ColExpiry, ColStatus, ColEmployee, ColSignatures, ColEdit};
    else
        columns_ = {ColId, ColAuthor, ColPublication, ColRoyalty, ColSignDate, ColExpiry,
                    ColStatus, ColSignatures};
    refresh();
}

int ContractTableModel::columnOf(int column) const {
    const auto it = std::ranges::find(columns_, column);
    return it == columns_.end() ? -1 : static_cast<int>(it - columns_.begin());
}

void ContractTableModel::setEmployeeId(int employeeId) {
    employeeId_ = employeeId;
    refresh();
}

int ContractTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(visible_.size());
}

int ContractTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(columns_.size());
}

QVariant ContractTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(visible_.size()) ||
        index.column() < 0 || index.column() >= static_cast<int>(columns_.size()))
        return {};
    const Contract& c = *visible_[index.row()];
    if (role == Qt::UserRole) return c.getId();
    if (role != Qt::DisplayRole) return {};
    switch (columns_[index.column()]) {
        case ColId: return c.getId();
        case ColAuthor: return QString::fromStdString(c.getAuthor()->getFullName());
        case ColPublication: return QString::fromStdString(c.getPublication()->getTitle());
        case ColRoyalty: return QString::number(c.getRoyaltyPercent(), 'f', 1) + " %";
        case ColSignDate: return QString::fromStdString(c.getSignDate());
        case ColExpiry: return QString::fromStdString(c.getExpiryDate());
        case ColStatus: return QString::fromUtf8(toString(c.getStatus()));
        case ColEmployee:
            if (c.getEmployeeId() == 0) return QString("—");
            try {
                return QString::fromStdString(employees_.findById(c.getEmployeeId())->getFullName());
            } catch (const ObjectNotFoundException&) {
                return QString("—");
            }
        case ColSignatures:
            return QString("автор: ") + (c.hasAuthorSignature() ? "да" : "нет") +
                   QString(", издательство: ") + (c.hasEmployeeSignature() ? "да" : "нет");
        default: break;
    }
    return {};                                   
}

QVariant ContractTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    if (section < 0 || section >= static_cast<int>(columns_.size())) return {};
    switch (columns_[section]) {
        case ColId: return QString("№");
        case ColAuthor: return QString("Автор");
        case ColPublication: return QString("Издание");
        case ColRoyalty: return QString("Роялти");
        case ColSignDate: return QString("Подписан");
        case ColExpiry: return QString("Действует до");
        case ColStatus: return QString("Статус");
        case ColEmployee: return QString("Сотрудник");
        case ColSignatures: return QString("Подписи");
        default: break;
    }
    return {};
}

void ContractTableModel::refresh() {
    beginResetModel();
    if (mode_ == Mode::All) {
        visible_ = repo_.getAll();
    } else {
        visible_.clear();
        if (employeeId_ != 0) {
            const auto allContracts = repo_.getAll();
            std::ranges::copy_if(allContracts, std::back_inserter(visible_),
                         [this](const ContractPtr& contract) {
                             return contract->getEmployeeId() == employeeId_;
                         });
        }
    }
    endResetModel();
}
