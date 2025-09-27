#pragma once
#include <QAbstractTableModel>
#include <QMap>
#include "DataModel.h"

class MemTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit MemTableModel(DataModel* model, QObject* parent=nullptr);
    int rowCount(const QModelIndex& parent=QModelIndex()) const override;
    int columnCount(const QModelIndex& parent=QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role=Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role=Qt::DisplayRole) const override;

public slots:
    void refresh();

private:
    DataModel* m_model;
    QList<BlockInfo> m_list;
    void rebuild();
};
