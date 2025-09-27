#include "MemTableModel.h"
#include <QBrush>

MemTableModel::MemTableModel(DataModel* model, QObject* parent)
    : QAbstractTableModel(parent), m_model(model) {
    connect(m_model, &DataModel::dataUpdated, this, &MemTableModel::refresh);
    rebuild();
}

int MemTableModel::rowCount(const QModelIndex& ) const { return m_list.size(); }
int MemTableModel::columnCount(const QModelIndex& ) const { return 4; }

QVariant MemTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) return {};
    if (role != Qt::DisplayRole) return {};
    const BlockInfo& b = m_list.at(index.row());
    switch(index.column()) {
        case 0: return QString("0x%1").arg(reinterpret_cast<quintptr>(b.addr), 0, 16);
        case 1: return QVariant::fromValue<long long>(b.size);
        case 2: return b.file;
        case 3: return b.line;
    }
    return {};
}

QVariant MemTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole) return {};
    if (orientation == Qt::Horizontal) {
        switch(section) {
            case 0: return "Address";
            case 1: return "Size (bytes)";
            case 2: return "File";
            case 3: return "Line";
        }
    }
    return {};
}

void MemTableModel::rebuild() {
    m_list.clear();
    auto map = m_model->currentBlocks();
    for (auto it = map.begin(); it != map.end(); ++it) m_list.append(it.value());
}

void MemTableModel::refresh() {
    beginResetModel();
    rebuild();
    endResetModel();
}
