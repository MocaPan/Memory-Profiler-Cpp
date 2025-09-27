#pragma once
#include <QAbstractTableModel>
#include "DataModel.h"
#include <QMap>

class AllocByFileModel : public QAbstractTableModel {
    Q_OBJECT
public:
    AllocByFileModel(DataModel* model, QObject* parent=nullptr);
    int rowCount(const QModelIndex& parent=QModelIndex()) const override;
    int columnCount(const QModelIndex& parent=QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role=Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role=Qt::DisplayRole) const override;

public slots:
    void refresh();

private:
    DataModel* m_model;
    QList<QPair<QString, QPair<quint64, quint64>>> m_rows; // file -> (count, bytes)
    void rebuild();
};
