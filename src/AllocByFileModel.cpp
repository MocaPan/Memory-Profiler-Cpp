#include "AllocByFileModel.h"
#include <algorithm>

AllocByFileModel::AllocByFileModel(DataModel* model, QObject* parent)
    : QAbstractTableModel(parent), m_model(model) {
    connect(m_model, &DataModel::dataUpdated, this, &AllocByFileModel::refresh);
    rebuild();
}

int AllocByFileModel::rowCount(const QModelIndex&) const { return m_rows.size(); }
int AllocByFileModel::columnCount(const QModelIndex&) const { return 3; }

QVariant AllocByFileModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || role != Qt::DisplayRole) return {};
    const auto& p = m_rows.at(index.row());
    if (index.column() == 0) return p.first;
    if (index.column() == 1) return QVariant::fromValue<qulonglong>(p.second.first);
    if (index.column() == 2) return QVariant::fromValue<qulonglong>(p.second.second);
    return {};
}

QVariant AllocByFileModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole) return {};
    if (orientation==Qt::Horizontal) {
        if (section==0) return "File";
        if (section==1) return "Count";
        if (section==2) return "Bytes";
    }
    return {};
}

void AllocByFileModel::rebuild() {
    m_rows.clear();
    QMap<QString, QPair<quint64, quint64>> map;
    auto blocks = m_model->currentBlocks();
    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        const BlockInfo& b = it.value();
        auto &entry = map[b.file];
        entry.first += 1;
        entry.second += b.size;
    }
    for (auto it = map.begin(); it != map.end(); ++it) {
        m_rows.append({it.key(), it.value()});
    }
    // sort descending by bytes
    std::sort(m_rows.begin(), m_rows.end(), [](auto&a, auto&b){ return a.second.second > b.second.second; });
}

void AllocByFileModel::refresh() {
    beginResetModel();
    rebuild();
    endResetModel();
}
