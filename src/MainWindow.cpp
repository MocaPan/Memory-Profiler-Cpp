#include "MainWindow.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QSplitter>
#include <QTableView>
#include <QHeaderView>
#include <QLabel>
#include <QTabWidget>
#include "MemoryMapModel.h"
#include <QTextEdit>
#include <QDateTime>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QLineSeries>
#include <QtCharts/QCategoryAxis>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    m_model = new DataModel(this);
    m_server = new ProfilerServer(m_model, this);
    connect(m_server, &ProfilerServer::logMessage, this, &MainWindow::onLog);

    m_memModel = new MemTableModel(m_model, this);
    m_fileModel = new AllocByFileModel(m_model, this);
    m_mapModel = new MemoryMapModel(this);

    setupUi();

    connect(m_model, &DataModel::dataUpdated, this, &MainWindow::updateOverview);
    connect(m_model, &DataModel::dataUpdated, this, &MainWindow::updateChart);
    connect(m_model, &DataModel::sessionEnded, this, &MainWindow::onSessionEnd);

    connect(m_model, &DataModel::blockAllocated, m_mapModel, &MemoryMapModel::addBlock);
    connect(m_model, &DataModel::blockFreed, m_mapModel, &MemoryMapModel::freeBlock);
}

void MainWindow::setupUi() {
    QWidget* central = new QWidget;
    setCentralWidget(central);
    QVBoxLayout* mainLay = new QVBoxLayout(central);

    // --- top controls ---
    QHBoxLayout* topControls = new QHBoxLayout;
    QPushButton* btnStartServer = new QPushButton("Start TCP Server (port 45454)");
    QPushButton* btnLaunch = new QPushButton("Launch Program and capture stdout");
    topControls->addWidget(btnStartServer);
    topControls->addWidget(btnLaunch);
    mainLay->addLayout(topControls);

    connect(btnStartServer, &QPushButton::clicked, this, &MainWindow::onStartServer);
    connect(btnLaunch, &QPushButton::clicked, this, &MainWindow::onLaunchProgram);

    QSplitter* splitter = new QSplitter(Qt::Vertical);
    mainLay->addWidget(splitter, 1);

    QTabWidget* tabs = new QTabWidget;
    splitter->addWidget(tabs);

    // ================= OVERVIEW TAB =================
    QWidget* overview = new QWidget;
    QVBoxLayout* ovLay = new QVBoxLayout(overview);
    QHBoxLayout* metrics = new QHBoxLayout;
    m_labelCurrentMem = new QLabel("Current mem: 0 MB");
    m_labelActiveAllocs = new QLabel("Active allocs: 0");
    m_labelLeaksBytes = new QLabel("Leaks MB: 0");
    m_labelMaxMem = new QLabel("Max mem: 0 MB");
    m_labelTotalAllocs = new QLabel("Total allocs: 0");
    metrics->addWidget(m_labelCurrentMem);
    metrics->addWidget(m_labelActiveAllocs);
    metrics->addWidget(m_labelLeaksBytes);
    metrics->addWidget(m_labelMaxMem);
    metrics->addWidget(m_labelTotalAllocs);
    ovLay->addLayout(metrics);

    // --- timeline chart ---
    m_series = new QLineSeries();
    QChart* chart = new QChart();
    chart->addSeries(m_series);
    m_axisX = new QValueAxis();
    m_axisX->setLabelFormat("%.1f");
    m_axisX->setTitleText("Time (s)");
    m_axisY = new QValueAxis();
    m_axisY->setTitleText("Memory (MB)");
    chart->addAxis(m_axisX, Qt::AlignBottom);
    chart->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisX);
    m_series->attachAxis(m_axisY);
    chart->legend()->hide();
    m_chartView = new QChartView(chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    ovLay->addWidget(m_chartView, 1);

    QLabel* top3lbl = new QLabel("Top files by allocation (top 3):");
    ovLay->addWidget(top3lbl);
    QTableView* top3Table = new QTableView;
    top3Table->setModel(m_fileModel);
    top3Table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ovLay->addWidget(top3Table);
    tabs->addTab(overview, "Overview");

    // ================= MEMORY MAP TAB =================
    QWidget* mapTab = new QWidget;
    QVBoxLayout* mapLay = new QVBoxLayout(mapTab);
    QTableView* mapTable = new QTableView;
    mapTable->setModel(m_mapModel);
    mapTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    mapLay->addWidget(mapTable);
    tabs->addTab(mapTab, "Memory Map");

    // ================= ALLOCATION BY FILE TAB =================
    QWidget* byFileTab = new QWidget;
    QVBoxLayout* bfLay = new QVBoxLayout(byFileTab);
    m_byFileTable = new QTableView;
    m_byFileTable->setModel(m_fileModel);
    m_byFileTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    bfLay->addWidget(m_byFileTable);
    tabs->addTab(byFileTab, "Allocation by File");

    // ================= MEMORY LEAKS TAB =================
    QWidget* leaksTab = new QWidget;
    QVBoxLayout* leaksLay = new QVBoxLayout(leaksTab);
    QLabel* lblLeaksInfo = new QLabel("Leaks summary will appear after SESSION_END.");
    leaksLay->addWidget(lblLeaksInfo);
    m_leaksTable = new QTableView;
    m_leaksTable->setModel(m_memModel);
    leaksLay->addWidget(m_leaksTable);

    // --- bar chart ---
    m_leakBarChartView = new QChartView(new QChart());
    leaksLay->addWidget(m_leakBarChartView);

    // --- pie chart ---
    m_leakPieChartView = new QChartView(new QChart());
    leaksLay->addWidget(m_leakPieChartView);

    // --- leak timeline chart ---
    m_leakTimelineView = new QChartView(new QChart());
    leaksLay->addWidget(m_leakTimelineView);

    tabs->addTab(leaksTab, "Memory Leaks");

    // ================= LOG =================
    m_logEdit = new QTextEdit;
    m_logEdit->setReadOnly(true);
    m_logEdit->setMaximumHeight(150);
    splitter->addWidget(m_logEdit);
}

void MainWindow::onStartServer() {
    bool ok = m_server->startServer(45454);
    if (!ok) onLog("Failed to start server on 45454");
}

void MainWindow::onLaunchProgram() {
    QString file = QFileDialog::getOpenFileName(this, "Select executable to run");
    if (file.isEmpty()) return;
    m_server->launchAndCapture(file, {});
}

void MainWindow::onLog(const QString& s) {
    m_logEdit->append(QString("[%1] %2").arg(QDateTime::currentDateTime().toString(), s));
}

void MainWindow::updateOverview() {
    double currentMB = double(m_model->currentBytes())/(1024.0*1024.0);
    m_labelCurrentMem->setText(QString("Current mem: %1 MB").arg(QString::number(currentMB, 'f', 3)));
    m_labelActiveAllocs->setText(QString("Active allocs: %1").arg(m_model->currentBlocks().size()));
    m_labelLeaksBytes->setText("Leaks MB: -");
    m_labelMaxMem->setText(QString("Max mem: %1 MB").arg(QString::number(double(m_model->maxBytes())/(1024.0*1024.0), 'f', 3)));
    m_labelTotalAllocs->setText(QString("Total allocs: %1").arg(m_model->totalAllocs()));
    m_memModel->refresh();
    m_fileModel->refresh();
}

void MainWindow::updateChart() {
    m_series->clear();
    auto pts = m_model->timelinePoints();
    double maxX = 0;
    double maxY = 0;
    for (auto &p : pts) {
        m_series->append(p.first, p.second);
        if (p.first > maxX) maxX = p.first;
        if (p.second > maxY) maxY = p.second;
    }
    m_axisX->setRange(0, std::max(10.0, maxX));
    m_axisY->setRange(0, std::max(1.0, maxY));
}

void MainWindow::onSessionEnd() {
    auto blocks = m_model->currentBlocks();
    quint64 total_leaked = 0;
    quint64 max_leak = 0;
    QString max_leak_file;
    QMap<QString, quint64> leaksPerFile;
    QVector<QPair<double,double>> leakTimeline;

    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        total_leaked += it.value().size;
        if (quint64(it.value().size) > max_leak) {
            max_leak = it.value().size;
            max_leak_file = it.value().file;
        }
        leaksPerFile[it.value().file] += it.value().size;

        // guardamos para la línea temporal
        double t = double(it.value().ts_ns) / 1e9;
        leakTimeline.append({t, double(it.value().size)/(1024.0*1024.0)});
    }

    double leakedMB = double(total_leaked)/(1024.0*1024.0);
    m_labelLeaksBytes->setText(QString("Leaks MB: %1").arg(QString::number(leakedMB, 'f', 3)));

    onLog(QString("SESSION_END: total leaked %1 bytes (%2 MB), biggest %3 bytes (file %4)")
          .arg(total_leaked).arg(leakedMB, 0, 'f', 3).arg(max_leak).arg(max_leak_file));

    m_memModel->refresh();

    // --- actualizar bar chart ---
    QBarSeries* barSeries = new QBarSeries();
    QBarSet* set = new QBarSet("Leaks (bytes)");
    QStringList categories;
    for (auto it = leaksPerFile.begin(); it != leaksPerFile.end(); ++it) {
        *set << it.value();
        categories << it.key();
    }
    barSeries->append(set);
    QChart* barChart = new QChart();
    barChart->addSeries(barSeries);
    QBarCategoryAxis* axisX = new QBarCategoryAxis();
    axisX->append(categories);
    barChart->addAxis(axisX, Qt::AlignBottom);
    barSeries->attachAxis(axisX);
    barChart->setTitle("Leaks per file");
    m_leakBarChartView->setChart(barChart);

    // --- actualizar pie chart ---
    QPieSeries* pieSeries = new QPieSeries();
    for (auto it = leaksPerFile.begin(); it != leaksPerFile.end(); ++it) {
        pieSeries->append(it.key(), it.value());
    }
    QChart* pieChart = new QChart();
    pieChart->addSeries(pieSeries);
    pieChart->setTitle("Leak distribution by file");
    m_leakPieChartView->setChart(pieChart);

    // --- actualizar leak timeline chart ---
    QLineSeries* leakSeries = new QLineSeries();
    for (auto &p : leakTimeline) leakSeries->append(p.first, p.second);
    QChart* leakChart = new QChart();
    leakChart->addSeries(leakSeries);
    QValueAxis* lx = new QValueAxis();
    lx->setTitleText("Time (s)");
    QValueAxis* ly = new QValueAxis();
    ly->setTitleText("Leaks (MB)");
    leakChart->addAxis(lx, Qt::AlignBottom);
    leakChart->addAxis(ly, Qt::AlignLeft);
    leakSeries->attachAxis(lx);
    leakSeries->attachAxis(ly);
    leakChart->setTitle("Leak timeline");
    m_leakTimelineView->setChart(leakChart);
}
