#pragma once
#include <QAbstractTableModel>
#include <QVector>
#include <QString>
#include "DataModel.h"

class MemoryMapModel : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit MemoryMapModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    void addBlock(const MemoryBlock& block);
    void freeBlock(const QString& address);

private:
    QVector<MemoryBlock> blocks;
};
