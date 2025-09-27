#pragma once
#include <QMainWindow>
#include <QtCharts>
#include "DataModel.h"
#include "ProfilerServer.h"
#include "MemTableModel.h"
#include "AllocByFileModel.h"
#include "MemoryMapModel.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);

private slots:
    void onStartServer();
    void onLaunchProgram();
    void onLog(const QString& s);
    void updateOverview();
    void updateChart();
    void onSessionEnd();

private:
    DataModel* m_model;
    ProfilerServer* m_server;
    MemTableModel* m_memModel;
    AllocByFileModel* m_fileModel;
    MemoryMapModel* m_mapModel;

    // UI elements
    QTextEdit* m_logEdit;
    QLabel* m_labelCurrentMem;
    QLabel* m_labelActiveAllocs;
    QLabel* m_labelLeaksBytes;
    QLabel* m_labelMaxMem;
    QLabel* m_labelTotalAllocs;

    QChartView* m_chartView;
    QLineSeries* m_series;
    QValueAxis* m_axisX;
    QValueAxis* m_axisY;

    QTableView* m_memTable;
    QTableView* m_byFileTable;
    QTableView* m_leaksTable;

    // --- nuevas gráficas para leaks ---
    QChartView* m_leakBarChartView;
    QChartView* m_leakPieChartView;
    QChartView* m_leakTimelineView;

    void setupUi();
};

