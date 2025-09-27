#include "MemoryMapModel.h"
#include <QBrush>
#include <QColor>

MemoryMapModel::MemoryMapModel(QObject* parent)
    : QAbstractTableModel(parent) {
}

int MemoryMapModel::rowCount(const QModelIndex& ) const {
    return blocks.size();
}

int MemoryMapModel::columnCount(const QModelIndex& ) const {
    return 5; // addr, size, file, line, active
}

QVariant MemoryMapModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= blocks.size())
        return {};

    const MemoryBlock& block = blocks.at(index.row());

    if (role == Qt::DisplayRole) {
        switch(index.column()) {
            case 0: return block.addr;
            case 1: return block.size;
            case 2: return block.file;
            case 3: return block.line;
            case 4: return block.active ? "Active" : "Freed";
        }
    }

    if (role == Qt::BackgroundRole) {
        return block.active ? QBrush(QColor(144,238,144))   // verde si activo
                            : QBrush(QColor(240,128,128)); // rojo si liberado
    }

    return {};
}

QVariant MemoryMapModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole) return {};
    if (orientation == Qt::Horizontal) {
        switch(section) {
            case 0: return "Address";
            case 1: return "Size (bytes)";
            case 2: return "File";
            case 3: return "Line";
            case 4: return "Status";
        }
    }
    return {};
}

void MemoryMapModel::addBlock(const MemoryBlock& block) {
    beginInsertRows(QModelIndex(), blocks.size(), blocks.size());
    blocks.append(block);
    endInsertRows();
}

void MemoryMapModel::freeBlock(const QString& address) {
    for (auto& block : blocks) {
        if (block.addr == address) {
            block.active = false;
            break;
        }
    }
    emit dataChanged(index(0,0), index(blocks.size()-1, columnCount()-1));
}
