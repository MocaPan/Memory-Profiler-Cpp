#pragma once
#include <QObject>
#include <QMap>
#include <QString>
#include <QDateTime>

struct BlockInfo {
    quintptr addr = 0;
    qint64 size = 0;
    QString file;
    int line = 0;
    qint64 ts_ns = 0;
};
struct MemoryBlock {
    QString addr;   // dirección en string (ej: "0x21ccbbb6de0")
    qint64 size;
    QString file;
    int line;
    qint64 ts_ns;
    bool active = true;   // 🔹 nuevo campo
};

class DataModel : public QObject {
    Q_OBJECT
public:
    explicit DataModel(QObject* parent = nullptr);

    // Parsers: recibir mensajes desde socket / stdout
    void processAlloc(quintptr addr, qint64 size, const QString& file, int line, qint64 ts_ns=0);
    void processFree(quintptr addr);
    void processSessionEnd();

    // Getters
    QMap<quintptr, BlockInfo> currentBlocks() const;
    qint64 currentBytes() const { return m_currentBytes; }
    qint64 maxBytes() const { return m_maxBytes; }
    quint64 totalAllocs() const { return m_totalAllocs; }
    quint64 totalFrees() const { return m_totalFrees; }

    // timeline access
    QVector<QPair<double,double>> timelinePoints() const { return m_timeline; } // seconds, MB

    signals:
    void dataUpdated();
    void sessionEnded();
    void blockAllocated(const MemoryBlock& block);
    void blockFreed(const QString& addr);

private:
    QMap<quintptr, BlockInfo> m_blocks;
    qint64 m_currentBytes = 0;
    qint64 m_maxBytes = 0;
    quint64 m_totalAllocs = 0;
    quint64 m_totalFrees = 0;

    qint64 m_start_ns = 0;
    QVector<QPair<double,double>> m_timeline; // time(s), MB
    void appendTimelinePoint(qint64 ts_ns);
};
