#include "diagnosticwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QComboBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QSplitter>
#include <QTabWidget>
#include <QFormLayout>

DiagnosticWidget::DiagnosticWidget(EtherCATMaster* master, QWidget* parent)
    : QWidget(parent)
    , logTable(nullptr)
    , wcHistoryTable(nullptr)
    , stateHistoryTable(nullptr)
    , statisticsText(nullptr)
    , clearButton(nullptr)
    , exportButton(nullptr)
    , startButton(nullptr)
    , stopButton(nullptr)
    , filterComboBox(nullptr)
    , totalCyclesLabel(nullptr)
    , successRateLabel(nullptr)
    , wcErrorsLabel(nullptr)
    , avgCycleTimeLabel(nullptr)
    , uptimeLabel(nullptr)
    , ethercatMaster(master)
    , updateTimer(nullptr)
    , monitoring(false)
{
    setupUI();
    setupConnections();

    // Create update timer
    updateTimer = new QTimer(this);
    updateTimer->setInterval(1000);  // Update every 1 second
    connect(updateTimer, &QTimer::timeout, this, &DiagnosticWidget::onUpdateStatistics);
}

DiagnosticWidget::~DiagnosticWidget()
{
    stopMonitoring();
}

void DiagnosticWidget::setupUI()
{
    setWindowTitle("EtherCAT Diagnostics");
    resize(1000, 700);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Top controls
    QHBoxLayout* controlLayout = new QHBoxLayout();

    QLabel* filterLabel = new QLabel("Filter:");
    controlLayout->addWidget(filterLabel);

    filterComboBox = new QComboBox();
    filterComboBox->addItem("All");
    filterComboBox->addItem("ERROR");
    filterComboBox->addItem("WARNING");
    filterComboBox->addItem("INFO");
    filterComboBox->addItem("CRITICAL");
    controlLayout->addWidget(filterComboBox);

    controlLayout->addStretch();

    startButton = new QPushButton("Start Monitoring");
    controlLayout->addWidget(startButton);

    stopButton = new QPushButton("Stop Monitoring");
    stopButton->setEnabled(false);
    controlLayout->addWidget(stopButton);

    clearButton = new QPushButton("Clear Logs");
    controlLayout->addWidget(clearButton);

    exportButton = new QPushButton("Export Logs...");
    controlLayout->addWidget(exportButton);

    mainLayout->addLayout(controlLayout);

    // Statistics panel
    QGroupBox* statsGroup = new QGroupBox("Network Statistics");
    QFormLayout* statsLayout = new QFormLayout(statsGroup);

    totalCyclesLabel = new QLabel("0");
    statsLayout->addRow("Total Cycles:", totalCyclesLabel);

    successRateLabel = new QLabel("100.0%");
    statsLayout->addRow("Success Rate:", successRateLabel);

    wcErrorsLabel = new QLabel("0");
    statsLayout->addRow("WC Errors:", wcErrorsLabel);

    avgCycleTimeLabel = new QLabel("0.0 ms");
    statsLayout->addRow("Avg Cycle Time:", avgCycleTimeLabel);

    uptimeLabel = new QLabel("00:00:00");
    statsLayout->addRow("Uptime:", uptimeLabel);

    mainLayout->addWidget(statsGroup);

    // Tab widget for different views
    QTabWidget* tabWidget = new QTabWidget();

    // Log tab
    QWidget* logTab = new QWidget();
    QVBoxLayout* logLayout = new QVBoxLayout(logTab);

    logTable = new QTableWidget(0, 5);
    logTable->setHorizontalHeaderLabels({"Timestamp", "Severity", "Source", "Slave", "Message"});
    logTable->horizontalHeader()->setStretchLastSection(true);
    logTable->setColumnWidth(0, 150);
    logTable->setColumnWidth(1, 80);
    logTable->setColumnWidth(2, 100);
    logTable->setColumnWidth(3, 60);
    logTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    logTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    logTable->setAlternatingRowColors(true);
    logLayout->addWidget(logTable);

    tabWidget->addTab(logTab, "Error Log");

    // Working Counter History tab
    QWidget* wcTab = new QWidget();
    QVBoxLayout* wcLayout = new QVBoxLayout(wcTab);

    wcHistoryTable = new QTableWidget(0, 4);
    wcHistoryTable->setHorizontalHeaderLabels({"Timestamp", "Expected", "Actual", "Status"});
    wcHistoryTable->horizontalHeader()->setStretchLastSection(true);
    wcHistoryTable->setColumnWidth(0, 150);
    wcHistoryTable->setColumnWidth(1, 80);
    wcHistoryTable->setColumnWidth(2, 80);
    wcHistoryTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    wcHistoryTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    wcHistoryTable->setAlternatingRowColors(true);
    wcLayout->addWidget(wcHistoryTable);

    tabWidget->addTab(wcTab, "Working Counter History");

    // State Change History tab
    QWidget* stateTab = new QWidget();
    QVBoxLayout* stateLayout = new QVBoxLayout(stateTab);

    stateHistoryTable = new QTableWidget(0, 5);
    stateHistoryTable->setHorizontalHeaderLabels({"Timestamp", "Slave", "Old State", "New State", "Result"});
    stateHistoryTable->horizontalHeader()->setStretchLastSection(true);
    stateHistoryTable->setColumnWidth(0, 150);
    stateHistoryTable->setColumnWidth(1, 60);
    stateHistoryTable->setColumnWidth(2, 100);
    stateHistoryTable->setColumnWidth(3, 100);
    stateHistoryTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    stateHistoryTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    stateHistoryTable->setAlternatingRowColors(true);
    stateLayout->addWidget(stateHistoryTable);

    tabWidget->addTab(stateTab, "State Changes");

    mainLayout->addWidget(tabWidget);
}

void DiagnosticWidget::setupConnections()
{
    connect(clearButton, &QPushButton::clicked, this, &DiagnosticWidget::onClearLogs);
    connect(exportButton, &QPushButton::clicked, this, &DiagnosticWidget::onExportLogs);
    connect(startButton, &QPushButton::clicked, this, &DiagnosticWidget::startMonitoring);
    connect(stopButton, &QPushButton::clicked, this, &DiagnosticWidget::stopMonitoring);
    connect(filterComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DiagnosticWidget::onFilterChanged);
}

void DiagnosticWidget::addEntry(const DiagnosticEntry& entry)
{
    // Add to log entries
    logEntries.append(entry);

    // Limit log size
    if (logEntries.size() > MAX_LOG_ENTRIES) {
        logEntries.removeFirst();
    }

    // Update statistics based on severity
    if (entry.severity == "ERROR" || entry.severity == "CRITICAL") {
        if (entry.source == "Working Counter") {
            statistics.wcErrors++;
        } else if (entry.source == "State") {
            statistics.stateErrors++;
        } else {
            statistics.communicationErrors++;
        }
    }

    updateLogTable();
}

void DiagnosticWidget::addWCEvent(int expected, int actual)
{
    WCHistoryEntry entry(expected, actual);
    wcHistory.append(entry);

    // Limit history size
    if (wcHistory.size() > MAX_WC_HISTORY) {
        wcHistory.removeFirst();
    }

    // Add to log if error
    if (expected != actual) {
        DiagnosticEntry logEntry("ERROR", "Working Counter",
            QString("WC mismatch: expected %1, got %2").arg(expected).arg(actual));
        addEntry(logEntry);
    }

    updateWCHistoryTable();
}

void DiagnosticWidget::addStateChange(int slavePosition, EtherCATState oldState,
                                      EtherCATState newState, bool success)
{
    StateChangeEntry entry(slavePosition, oldState, newState, success);
    stateHistory.append(entry);

    // Limit history size
    if (stateHistory.size() > MAX_STATE_HISTORY) {
        stateHistory.removeFirst();
    }

    // Add to log
    QString severity = success ? "INFO" : "ERROR";
    QString message = QString("Slave %1: %2 -> %3")
        .arg(slavePosition)
        .arg(ethercatStateToString(oldState))
        .arg(ethercatStateToString(newState));

    if (!success) {
        message += " (FAILED)";
    }

    DiagnosticEntry logEntry(severity, "State", message, slavePosition);
    addEntry(logEntry);

    updateStateHistoryTable();
}

void DiagnosticWidget::clearLogs()
{
    logEntries.clear();
    wcHistory.clear();
    stateHistory.clear();
    statistics.reset();

    updateLogTable();
    updateWCHistoryTable();
    updateStateHistoryTable();
    updateStatisticsDisplay();
}

void DiagnosticWidget::exportLogs(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Failed",
            QString("Could not open file for writing:\n%1").arg(filePath));
        return;
    }

    QTextStream out(&file);

    // Write header
    out << "EtherCAT Diagnostic Log Export\n";
    out << "Generated: " << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss") << "\n";
    out << "========================================\n\n";

    // Write statistics
    out << "Network Statistics:\n";
    out << "  Total Cycles: " << statistics.totalCycles << "\n";
    out << "  Successful Cycles: " << statistics.successfulCycles << "\n";
    out << "  WC Errors: " << statistics.wcErrors << "\n";
    out << "  State Errors: " << statistics.stateErrors << "\n";
    out << "  Communication Errors: " << statistics.communicationErrors << "\n";
    out << "  Average Cycle Time: " << statistics.averageCycleTime << " ms\n";
    out << "  Max Cycle Time: " << statistics.maxCycleTime << " ms\n";
    out << "  Min Cycle Time: " << statistics.minCycleTime << " ms\n";
    out << "\n";

    // Write error log
    out << "Error Log:\n";
    out << "Timestamp\tSeverity\tSource\tSlave\tMessage\n";
    for (const DiagnosticEntry& entry : logEntries) {
        out << entry.timestamp.toString("yyyy-MM-dd HH:mm:ss") << "\t";
        out << entry.severity << "\t";
        out << entry.source << "\t";
        out << (entry.slavePosition >= 0 ? QString::number(entry.slavePosition) : "-") << "\t";
        out << entry.message << "\n";
    }
    out << "\n";

    // Write WC history
    out << "Working Counter History:\n";
    out << "Timestamp\tExpected\tActual\tStatus\n";
    for (const WCHistoryEntry& entry : wcHistory) {
        out << entry.timestamp.toString("yyyy-MM-dd HH:mm:ss") << "\t";
        out << entry.expected << "\t";
        out << entry.actual << "\t";
        out << (entry.expected == entry.actual ? "OK" : "ERROR") << "\n";
    }
    out << "\n";

    // Write state history
    out << "State Change History:\n";
    out << "Timestamp\tSlave\tOld State\tNew State\tResult\n";
    for (const StateChangeEntry& entry : stateHistory) {
        out << entry.timestamp.toString("yyyy-MM-dd HH:mm:ss") << "\t";
        out << entry.slavePosition << "\t";
        out << ethercatStateToString(entry.oldState) << "\t";
        out << ethercatStateToString(entry.newState) << "\t";
        out << (entry.success ? "SUCCESS" : "FAILED") << "\n";
    }

    file.close();
}

void DiagnosticWidget::startMonitoring()
{
    monitoring = true;
    updateTimer->start();
    startButton->setEnabled(false);
    stopButton->setEnabled(true);

    // Add initial entry
    DiagnosticEntry entry("INFO", "Monitor", "Diagnostic monitoring started");
    addEntry(entry);
}

void DiagnosticWidget::stopMonitoring()
{
    monitoring = false;
    updateTimer->stop();
    startButton->setEnabled(true);
    stopButton->setEnabled(false);

    // Add final entry
    DiagnosticEntry entry("INFO", "Monitor", "Diagnostic monitoring stopped");
    addEntry(entry);
}

void DiagnosticWidget::onUpdateStatistics()
{
    if (!ethercatMaster || !monitoring) {
        return;
    }

    // Update cycle statistics
    if (ethercatMaster->isCommunicating()) {
        statistics.totalCycles++;
        // In a real implementation, you would track actual cycle time
        // For now, assume successful if communicating
        statistics.successfulCycles++;
    }

    updateStatisticsDisplay();
}

void DiagnosticWidget::onClearLogs()
{
    QMessageBox::StandardButton reply = QMessageBox::question(this,
        "Clear Logs",
        "Are you sure you want to clear all diagnostic logs?",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        clearLogs();
    }
}

void DiagnosticWidget::onExportLogs()
{
    QString fileName = QFileDialog::getSaveFileName(this,
        "Export Diagnostic Logs",
        QString("diagnostic_log_%1.txt")
            .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")),
        "Text Files (*.txt);;All Files (*)");

    if (!fileName.isEmpty()) {
        exportLogs(fileName);
        QMessageBox::information(this, "Export Complete",
            "Diagnostic logs exported successfully.");
    }
}

void DiagnosticWidget::onFilterChanged(int index)
{
    Q_UNUSED(index);
    updateLogTable();
}

void DiagnosticWidget::updateStatisticsDisplay()
{
    // Total cycles
    totalCyclesLabel->setText(QString::number(statistics.totalCycles));

    // Success rate
    double successRate = statistics.totalCycles > 0 ?
        (100.0 * statistics.successfulCycles / statistics.totalCycles) : 100.0;
    successRateLabel->setText(QString("%1%").arg(successRate, 0, 'f', 2));

    // WC errors
    wcErrorsLabel->setText(QString::number(statistics.wcErrors));

    // Average cycle time
    avgCycleTimeLabel->setText(QString("%1 ms")
        .arg(statistics.averageCycleTime, 0, 'f', 3));

    // Uptime
    qint64 uptime = statistics.startTime.secsTo(QDateTime::currentDateTime());
    int hours = uptime / 3600;
    int minutes = (uptime % 3600) / 60;
    int seconds = uptime % 60;
    uptimeLabel->setText(QString("%1:%2:%3")
        .arg(hours, 2, 10, QChar('0'))
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0')));
}

void DiagnosticWidget::updateLogTable()
{
    QString filter = filterComboBox->currentText();

    logTable->setRowCount(0);

    for (const DiagnosticEntry& entry : logEntries) {
        // Apply filter
        if (filter != "All" && entry.severity != filter) {
            continue;
        }

        int row = logTable->rowCount();
        logTable->insertRow(row);

        // Timestamp
        QTableWidgetItem* timeItem = new QTableWidgetItem(
            entry.timestamp.toString("yyyy-MM-dd HH:mm:ss"));
        logTable->setItem(row, 0, timeItem);

        // Severity
        QTableWidgetItem* severityItem = new QTableWidgetItem(entry.severity);
        severityItem->setForeground(QBrush(QColor(severityToColor(entry.severity))));
        logTable->setItem(row, 1, severityItem);

        // Source
        logTable->setItem(row, 2, new QTableWidgetItem(entry.source));

        // Slave
        QString slaveStr = entry.slavePosition >= 0 ?
            QString::number(entry.slavePosition) : "-";
        logTable->setItem(row, 3, new QTableWidgetItem(slaveStr));

        // Message
        logTable->setItem(row, 4, new QTableWidgetItem(entry.message));
    }

    // Scroll to bottom
    logTable->scrollToBottom();
}

void DiagnosticWidget::updateWCHistoryTable()
{
    wcHistoryTable->setRowCount(0);

    for (const WCHistoryEntry& entry : wcHistory) {
        int row = wcHistoryTable->rowCount();
        wcHistoryTable->insertRow(row);

        // Timestamp
        wcHistoryTable->setItem(row, 0, new QTableWidgetItem(
            entry.timestamp.toString("yyyy-MM-dd HH:mm:ss")));

        // Expected
        wcHistoryTable->setItem(row, 1, new QTableWidgetItem(
            QString::number(entry.expected)));

        // Actual
        wcHistoryTable->setItem(row, 2, new QTableWidgetItem(
            QString::number(entry.actual)));

        // Status
        bool ok = (entry.expected == entry.actual);
        QTableWidgetItem* statusItem = new QTableWidgetItem(ok ? "OK" : "ERROR");
        statusItem->setForeground(QBrush(QColor(ok ? "#28a745" : "#dc3545")));
        wcHistoryTable->setItem(row, 3, statusItem);
    }

    // Scroll to bottom
    wcHistoryTable->scrollToBottom();
}

void DiagnosticWidget::updateStateHistoryTable()
{
    stateHistoryTable->setRowCount(0);

    for (const StateChangeEntry& entry : stateHistory) {
        int row = stateHistoryTable->rowCount();
        stateHistoryTable->insertRow(row);

        // Timestamp
        stateHistoryTable->setItem(row, 0, new QTableWidgetItem(
            entry.timestamp.toString("yyyy-MM-dd HH:mm:ss")));

        // Slave
        stateHistoryTable->setItem(row, 1, new QTableWidgetItem(
            QString::number(entry.slavePosition)));

        // Old State
        stateHistoryTable->setItem(row, 2, new QTableWidgetItem(
            ethercatStateToString(entry.oldState)));

        // New State
        stateHistoryTable->setItem(row, 3, new QTableWidgetItem(
            ethercatStateToString(entry.newState)));

        // Result
        QTableWidgetItem* resultItem = new QTableWidgetItem(
            entry.success ? "SUCCESS" : "FAILED");
        resultItem->setForeground(QBrush(QColor(
            entry.success ? "#28a745" : "#dc3545")));
        stateHistoryTable->setItem(row, 4, resultItem);
    }

    // Scroll to bottom
    stateHistoryTable->scrollToBottom();
}

QString DiagnosticWidget::severityToColor(const QString& severity)
{
    if (severity == "CRITICAL") return "#8b0000";  // Dark red
    if (severity == "ERROR") return "#dc3545";     // Red
    if (severity == "WARNING") return "#ffc107";   // Yellow
    if (severity == "INFO") return "#17a2b8";      // Cyan
    return "#000000";  // Black
}
