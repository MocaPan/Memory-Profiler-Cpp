#include "ProfilerServer.h"
#include <QDateTime>
#include <QTextStream>
#include <QDebug>

static const QString PREFIX = "[PROFILER->GUI]";

ProfilerServer::ProfilerServer(DataModel* model, QObject* parent)
    : QObject(parent), m_model(model) {
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &ProfilerServer::onNewConnection);

    m_proc = new QProcess(this);
    connect(m_proc, &QProcess::readyReadStandardOutput, this, &ProfilerServer::onProcessStdout);
    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &ProfilerServer::onProcessFinished);
}

bool ProfilerServer::startServer(quint16 port) {
    if (!m_server->listen(QHostAddress::Any, port)) {
        emit logMessage(QString("Failed to start server on port %1").arg(port));
        return false;
    }
    emit logMessage(QString("Server listening on port %1").arg(port));
    return true;
}

void ProfilerServer::onNewConnection() {
    while (m_server->hasPendingConnections()) {
        QTcpSocket* s = m_server->nextPendingConnection();
        connect(s, &QTcpSocket::readyRead, this, &ProfilerServer::onSocketReadyRead);
        connect(s, &QTcpSocket::disconnected, s, &QTcpSocket::deleteLater);
        m_clients.append(s);
        emit logMessage("Client connected");
    }
}

void ProfilerServer::onSocketReadyRead() {
    QTcpSocket* s = qobject_cast<QTcpSocket*>(sender());
    if (!s) return;
    while (s->canReadLine()) {
        QByteArray line = s->readLine();
        handleLine(QString::fromUtf8(line).trimmed());
    }
    // handle partial lines if any
    if (s->bytesAvailable()) {
        QByteArray rest = s->readAll();
        QStringList parts = QString::fromUtf8(rest).split('\n', Qt::SkipEmptyParts);
        for (auto &p : parts) handleLine(p.trimmed());
    }
}

void ProfilerServer::onProcessStdout() {
    QByteArray data = m_proc->readAllStandardOutput();
    QString s = QString::fromUtf8(data);
    QStringList lines = s.split('\n', Qt::SkipEmptyParts);
    for (const QString& line : lines) handleLine(line.trimmed());
}

bool ProfilerServer::launchAndCapture(const QString& programPath, const QStringList& args) {
    if (m_proc->state() != QProcess::NotRunning) {
        emit logMessage("Process already running");
        return false;
    }
    emit logMessage(QString("Launching %1").arg(programPath));
    m_proc->start(programPath, args);
    if (!m_proc->waitForStarted(3000)) {
        emit logMessage("Failed to start process");
        return false;
    }
    return true;
}

void ProfilerServer::onProcessFinished(int code, QProcess::ExitStatus status) {
    Q_UNUSED(code);
    Q_UNUSED(status);
    emit logMessage("Process finished");
    // signal session end to model
    m_model->processSessionEnd();
}

void ProfilerServer::handleLine(const QString& line) {
    if (!line.contains(PREFIX)) return;
    QString payload = line.section(PREFIX, 1).trimmed();
    // payload: ALLOC;addr;size;file;line  OR FREE;addr  OR SESSION_END
    if (payload.startsWith("ALLOC")) {
        QStringList parts = payload.split(';');
        // parts[0] = "ALLOC"
        // parts[1] = addr
        // parts[2] = size
        // parts[3] = file
        // parts[4] = line
        if (parts.size() >= 5) {
            bool okAddr = false;
            quintptr addr = parts[1].trimmed().toULongLong(&okAddr, 0);
            qint64 size = parts[2].toLongLong();
            QString file = parts[3];
            int lineNum = parts[4].toInt();
            m_model->processAlloc(addr, size, file, lineNum);
        }
    } else if (payload.startsWith("FREE")) {
        QStringList parts = payload.split(';');
        if (parts.size() >= 2) {
            bool okAddr = false;
            quintptr addr = parts[1].trimmed().toULongLong(&okAddr, 0);
            m_model->processFree(addr);
        }
    } else if (payload.startsWith("SESSION_END")) {
        m_model->processSessionEnd();
    }
    emit logMessage(QString("RX: %1").arg(payload));
}
