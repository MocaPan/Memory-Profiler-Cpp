#include "DataModel.h"
#include <algorithm>

static inline qint64 now_ns() {
    return QDateTime::currentDateTimeUtc().toMSecsSinceEpoch() * 1000000LL; // ms -> ns (approx)
}

DataModel::DataModel(QObject* parent) : QObject(parent) {
    m_start_ns = now_ns();
}

void DataModel::appendTimelinePoint(qint64 ts_ns) {
    double t = double(ts_ns - m_start_ns) / 1e9;
    double mb = double(m_currentBytes) / (1024.0*1024.0);
    m_timeline.append({t, mb});
    // keep timeline reasonable length (e.g., 500 points)
    if (m_timeline.size() > 1000) m_timeline.remove(0, m_timeline.size()-1000);
}

void DataModel::processAlloc(quintptr addr, qint64 size, const QString& file, int line, qint64 ts_ns) {
    if (addr == 0 || size <= 0) return;

    BlockInfo bi;
    bi.addr = addr;
    bi.size = size;
    bi.file = file;
    bi.line = line;
    bi.ts_ns = (ts_ns==0? now_ns(): ts_ns);

    m_blocks[addr] = bi;
    m_currentBytes += size;
    m_totalAllocs++;
    m_maxBytes = std::max(m_maxBytes, m_currentBytes);

    appendTimelinePoint(bi.ts_ns);

    // 🔹 Convertimos a MemoryBlock para la GUI
    MemoryBlock mb;
    mb.addr = QString("0x%1").arg(addr, 0, 16);
    mb.size = size;
    mb.file = file;
    mb.line = line;
    mb.ts_ns = bi.ts_ns;

    emit blockAllocated(mb);   // avisamos al mapa
    emit dataUpdated();
}

void DataModel::processFree(quintptr addr) {
    if (addr == 0) return;
    if (m_blocks.contains(addr)) {
        m_currentBytes -= m_blocks[addr].size;
        m_blocks.remove(addr);
    }
    m_totalFrees++;
    appendTimelinePoint(now_ns());

    emit blockFreed(QString("0x%1").arg(addr, 0, 16));  // 🔹 usamos QString
    emit dataUpdated();
}

void DataModel::processSessionEnd() {
    emit sessionEnded();
}

QMap<quintptr, BlockInfo> DataModel::currentBlocks() const {
    return m_blocks;
}
