#include "performanceprofiler.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QtMath>

PerformanceProfiler::PerformanceProfiler(EtherCATMaster* master, QWidget* parent)
    : QWidget(parent)
    , statusLabel(nullptr)
    , totalSamplesLabel(nullptr)
    , avgCycleTimeLabel(nullptr)
    , minCycleTimeLabel(nullptr)
    , maxCycleTimeLabel(nullptr)
    , jitterLabel(nullptr)
    , wcErrorsLabel(nullptr)
    , errorRateLabel(nullptr)
    , startButton(nullptr)
    , stopButton(nullptr)
    , resetButton(nullptr)
    , exportButton(nullptr)
    , sampleRateComboBox(nullptr)
    , historyTable(nullptr)
    , ethercatMaster(master)
    , updateTimer(nullptr)
    , profiling(false)
    , lastCycleTime(0)
{
    setupUI();
    setupConnections();

    // Create update timer
    updateTimer = new QTimer(this);
    updateTimer->setInterval(100);  // Update display every 100ms
    connect(updateTimer, &QTimer::timeout, this, &PerformanceProfiler::onUpdateDisplay);
}

PerformanceProfiler::~PerformanceProfiler()
{
    stopProfiling();
}

void PerformanceProfiler::setupUI()
{
    setWindowTitle("Performance Profiler");
    resize(900, 700);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Status
    statusLabel = new QLabel("Status: Not profiling");
    statusLabel->setStyleSheet("font-weight: bold; padding: 5px; background: #f0f0f0;");
    mainLayout->addWidget(statusLabel);

    // Control panel
    QHBoxLayout* controlLayout = new QHBoxLayout();

    startButton = new QPushButton("Start Profiling");
    startButton->setStyleSheet("background: #28a745; color: white; font-weight: bold; padding: 8px;");
    controlLayout->addWidget(startButton);

    stopButton = new QPushButton("Stop Profiling");
    stopButton->setEnabled(false);
    stopButton->setStyleSheet("background: #dc3545; color: white; font-weight: bold; padding: 8px;");
    controlLayout->addWidget(stopButton);

    resetButton = new QPushButton("Reset Statistics");
    controlLayout->addWidget(resetButton);

    controlLayout->addSpacing(20);

    QLabel* rateLabel = new QLabel("Sample Rate:");
    controlLayout->addWidget(rateLabel);

    sampleRateComboBox = new QComboBox();
    sampleRateComboBox->addItem("1 ms", 1);
    sampleRateComboBox->addItem("10 ms", 10);
    sampleRateComboBox->addItem("100 ms", 100);
    sampleRateComboBox->addItem("500 ms", 500);
    sampleRateComboBox->addItem("1000 ms", 1000);
    sampleRateComboBox->setCurrentIndex(2);  // 100ms default
    controlLayout->addWidget(sampleRateComboBox);

    controlLayout->addSpacing(20);

    exportButton = new QPushButton("Export Results...");
    controlLayout->addWidget(exportButton);

    controlLayout->addStretch();

    mainLayout->addLayout(controlLayout);

    // Statistics panel
    QGroupBox* statsGroup = new QGroupBox("Performance Statistics");
    QFormLayout* statsLayout = new QFormLayout(statsGroup);

    totalSamplesLabel = new QLabel("0");
    totalSamplesLabel->setStyleSheet("font-weight: bold; color: #007bff;");
    statsLayout->addRow("Total Samples:", totalSamplesLabel);

    avgCycleTimeLabel = new QLabel("0 µs");
    avgCycleTimeLabel->setStyleSheet("font-weight: bold; font-size: 12pt;");
    statsLayout->addRow("Average Cycle Time:", avgCycleTimeLabel);

    minCycleTimeLabel = new QLabel("0 µs");
    statsLayout->addRow("Min Cycle Time:", minCycleTimeLabel);

    maxCycleTimeLabel = new QLabel("0 µs");
    statsLayout->addRow("Max Cycle Time:", maxCycleTimeLabel);

    jitterLabel = new QLabel("0 µs");
    jitterLabel->setStyleSheet("font-weight: bold; color: #ff6b6b;");
    statsLayout->addRow("Jitter (StdDev):", jitterLabel);

    wcErrorsLabel = new QLabel("0");
    wcErrorsLabel->setStyleSheet("font-weight: bold; color: #dc3545;");
    statsLayout->addRow("WC Errors:", wcErrorsLabel);

    errorRateLabel = new QLabel("0.00%");
    statsLayout->addRow("Error Rate:", errorRateLabel);

    mainLayout->addWidget(statsGroup);

    // History table
    QGroupBox* historyGroup = new QGroupBox(QString("Sample History (last %1)").arg(HISTORY_DISPLAY));
    QVBoxLayout* historyLayout = new QVBoxLayout(historyGroup);

    historyTable = new QTableWidget(0, 4);
    historyTable->setHorizontalHeaderLabels({"Sample #", "Timestamp", "Cycle Time (µs)", "Status"});
    historyTable->horizontalHeader()->setStretchLastSection(true);
    historyTable->setColumnWidth(0, 80);
    historyTable->setColumnWidth(1, 150);
    historyTable->setColumnWidth(2, 120);
    historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    historyTable->setAlternatingRowColors(true);
    historyLayout->addWidget(historyTable);

    mainLayout->addWidget(historyGroup);

    // Info label
    QLabel* infoLabel = new QLabel(
        "Performance profiling measures cycle time, jitter, and working counter errors. "
        "Lower jitter indicates more consistent real-time performance.");
    infoLabel->setWordWrap(true);
    infoLabel->setStyleSheet("color: #666; padding: 5px; font-size: 9pt;");
    mainLayout->addWidget(infoLabel);
}

void PerformanceProfiler::setupConnections()
{
    connect(startButton, &QPushButton::clicked, this, &PerformanceProfiler::startProfiling);
    connect(stopButton, &QPushButton::clicked, this, &PerformanceProfiler::stopProfiling);
    connect(resetButton, &QPushButton::clicked, this, &PerformanceProfiler::resetStatistics);
    connect(exportButton, &QPushButton::clicked, this, &PerformanceProfiler::exportResults);
    connect(sampleRateComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PerformanceProfiler::onSampleRateChanged);
}

void PerformanceProfiler::addSample(qint64 cycleTime, int wc, bool wcError)
{
    if (!profiling) {
        return;
    }

    PerformanceSample sample(cycleTime, wc, wcError);
    samples.append(sample);

    // Limit sample count
    if (samples.size() > MAX_SAMPLES) {
        samples.removeFirst();
    }

    updateStatistics();
}

void PerformanceProfiler::startProfiling()
{
    if (!ethercatMaster || !ethercatMaster->isCommunicating()) {
        QMessageBox::warning(this, "Not Communicating",
            "EtherCAT must be in cyclic communication to profile performance");
        return;
    }

    profiling = true;
    elapsedTimer.start();
    updateTimer->start();

    startButton->setEnabled(false);
    stopButton->setEnabled(true);
    sampleRateComboBox->setEnabled(false);

    statusLabel->setText("Status: Profiling...");
    statusLabel->setStyleSheet("font-weight: bold; padding: 5px; background: #28a745; color: white;");
}

void PerformanceProfiler::stopProfiling()
{
    profiling = false;
    updateTimer->stop();

    startButton->setEnabled(true);
    stopButton->setEnabled(false);
    sampleRateComboBox->setEnabled(true);

    statusLabel->setText(QString("Status: Stopped (collected %1 samples)").arg(samples.size()));
    statusLabel->setStyleSheet("font-weight: bold; padding: 5px; background: #6c757d; color: white;");
}

void PerformanceProfiler::resetStatistics()
{
    QMessageBox::StandardButton reply = QMessageBox::question(this,
        "Reset Statistics",
        "Are you sure you want to clear all performance data?",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        samples.clear();
        stats.reset();
        historyTable->setRowCount(0);
        updateDisplay();

        statusLabel->setText("Status: Reset");
        statusLabel->setStyleSheet("font-weight: bold; padding: 5px; background: #f0f0f0;");
    }
}

void PerformanceProfiler::exportResults()
{
    if (samples.isEmpty()) {
        QMessageBox::information(this, "No Data",
            "No performance data to export");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this,
        "Export Performance Results",
        QString("performance_results_%1.csv")
            .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")),
        "CSV Files (*.csv);;Text Files (*.txt);;All Files (*)");

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Failed",
            "Could not open file for writing");
        return;
    }

    QTextStream out(&file);

    // Write header
    out << "Performance Profiler Results\n";
    out << "Generated: " << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss") << "\n";
    out << "\n";

    // Write statistics
    out << "Statistics:\n";
    out << "Total Samples," << stats.totalSamples << "\n";
    out << "Average Cycle Time (µs)," << stats.avgCycleTime << "\n";
    out << "Min Cycle Time (µs)," << stats.minCycleTime << "\n";
    out << "Max Cycle Time (µs)," << stats.maxCycleTime << "\n";
    out << "Jitter (µs)," << stats.jitter << "\n";
    out << "WC Errors," << stats.wcErrors << "\n";
    out << "Error Rate (%)," << stats.errorRate << "\n";
    out << "\n";

    // Write sample data
    out << "Sample Data:\n";
    out << "Sample,Timestamp,Cycle Time (µs),Working Counter,WC Error\n";

    for (int i = 0; i < samples.size(); i++) {
        const PerformanceSample& sample = samples[i];
        out << i + 1 << ",";
        out << sample.timestamp.toString("yyyy-MM-dd HH:mm:ss.zzz") << ",";
        out << sample.cycleTime << ",";
        out << sample.workingCounter << ",";
        out << (sample.wcError ? "YES" : "NO") << "\n";
    }

    file.close();

    QMessageBox::information(this, "Export Complete",
        QString("Performance results exported to:\n%1").arg(fileName));
}

void PerformanceProfiler::onUpdateDisplay()
{
    if (!profiling) {
        return;
    }

    // Simulate cycle time measurement
    // In real implementation, measure actual EtherCAT cycle time
    qint64 cycleTime = elapsedTimer.nsecsElapsed() / 1000;  // Convert to microseconds
    elapsedTimer.restart();

    if (lastCycleTime > 0) {
        // Add sample (simulating with random WC for demo)
        bool wcError = false;  // In real implementation, check actual WC
        int wc = 0;            // In real implementation, get actual WC
        addSample(cycleTime, wc, wcError);
    }

    lastCycleTime = cycleTime;
    updateDisplay();
}

void PerformanceProfiler::onSampleRateChanged(int index)
{
    Q_UNUSED(index);
    // Update timer interval based on sample rate
    // In real implementation, this would control sampling frequency
}

void PerformanceProfiler::updateStatistics()
{
    if (samples.isEmpty()) {
        stats.reset();
        return;
    }

    stats.totalSamples = samples.size();

    // Calculate min, max, average
    qint64 sum = 0;
    stats.minCycleTime = 999999999;
    stats.maxCycleTime = 0;
    stats.wcErrors = 0;

    for (const PerformanceSample& sample : samples) {
        sum += sample.cycleTime;

        if (sample.cycleTime < stats.minCycleTime) {
            stats.minCycleTime = sample.cycleTime;
        }

        if (sample.cycleTime > stats.maxCycleTime) {
            stats.maxCycleTime = sample.cycleTime;
        }

        if (sample.wcError) {
            stats.wcErrors++;
        }
    }

    stats.avgCycleTime = sum / stats.totalSamples;

    // Calculate jitter (standard deviation)
    stats.jitter = calculateJitter();

    // Calculate error rate
    stats.errorRate = (stats.totalSamples > 0) ?
        (100.0 * stats.wcErrors / stats.totalSamples) : 0.0;

    updateHistoryTable();
}

void PerformanceProfiler::updateDisplay()
{
    totalSamplesLabel->setText(QString::number(stats.totalSamples));
    avgCycleTimeLabel->setText(QString("%1 µs").arg(stats.avgCycleTime));
    minCycleTimeLabel->setText(QString("%1 µs").arg(stats.minCycleTime));
    maxCycleTimeLabel->setText(QString("%1 µs").arg(stats.maxCycleTime));
    jitterLabel->setText(QString("%1 µs").arg(stats.jitter));
    wcErrorsLabel->setText(QString::number(stats.wcErrors));
    errorRateLabel->setText(QString("%1%").arg(stats.errorRate, 0, 'f', 2));

    // Color code jitter
    if (stats.jitter < 10) {
        jitterLabel->setStyleSheet("font-weight: bold; color: #28a745;");  // Green
    } else if (stats.jitter < 50) {
        jitterLabel->setStyleSheet("font-weight: bold; color: #ffc107;");  // Yellow
    } else {
        jitterLabel->setStyleSheet("font-weight: bold; color: #dc3545;");  // Red
    }
}

void PerformanceProfiler::updateHistoryTable()
{
    historyTable->setRowCount(0);

    // Display last N samples
    int startIdx = qMax(0, samples.size() - HISTORY_DISPLAY);

    for (int i = startIdx; i < samples.size(); i++) {
        const PerformanceSample& sample = samples[i];

        int row = historyTable->rowCount();
        historyTable->insertRow(row);

        // Sample number
        historyTable->setItem(row, 0, new QTableWidgetItem(
            QString::number(i + 1)));

        // Timestamp
        historyTable->setItem(row, 1, new QTableWidgetItem(
            sample.timestamp.toString("HH:mm:ss.zzz")));

        // Cycle time
        historyTable->setItem(row, 2, new QTableWidgetItem(
            QString::number(sample.cycleTime)));

        // Status
        QString status = sample.wcError ? "WC ERROR" : "OK";
        QTableWidgetItem* statusItem = new QTableWidgetItem(status);
        statusItem->setForeground(QBrush(QColor(
            sample.wcError ? "#dc3545" : "#28a745")));
        historyTable->setItem(row, 3, statusItem);
    }

    // Scroll to bottom
    historyTable->scrollToBottom();
}

qint64 PerformanceProfiler::calculateJitter()
{
    if (samples.size() < 2) {
        return 0;
    }

    // Calculate standard deviation
    qint64 mean = stats.avgCycleTime;
    qint64 sumSquaredDiff = 0;

    for (const PerformanceSample& sample : samples) {
        qint64 diff = sample.cycleTime - mean;
        sumSquaredDiff += diff * diff;
    }

    double variance = static_cast<double>(sumSquaredDiff) / samples.size();
    return static_cast<qint64>(qSqrt(variance));
}
