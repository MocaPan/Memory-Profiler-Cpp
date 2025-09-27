#pragma once
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QProcess>
#include "DataModel.h"

class ProfilerServer : public QObject {
    Q_OBJECT
public:
    explicit ProfilerServer(DataModel* model, QObject* parent=nullptr);

    // TCP server
    bool startServer(quint16 port);

    // Launch an executable and capture stdout
    bool launchAndCapture(const QString& programPath, const QStringList& args = {});

    signals:
        void logMessage(const QString& msg);

private slots:
    void onNewConnection();
    void onSocketReadyRead();
    void onProcessStdout();
    void onProcessFinished(int code, QProcess::ExitStatus status);

private:
    QTcpServer* m_server = nullptr;
    QList<QTcpSocket*> m_clients;
    QProcess* m_proc = nullptr;
    DataModel* m_model;
    void handleLine(const QString& line);
};
