#ifndef DIAGNOSTICWIDGET_H
#define DIAGNOSTICWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QTimer>
#include <QDateTime>
#include <QVector>
#include "ethercat/ethercatmaster.h"

/**
 * @brief Diagnostic Entry
 */
struct DiagnosticEntry {
    QDateTime timestamp;
    QString severity;       // INFO, WARNING, ERROR, CRITICAL
    QString source;         // EtherCAT, Network, Slave, etc.
    QString message;
    int slavePosition;      // -1 for global

    DiagnosticEntry()
        : slavePosition(-1)
    {}

    DiagnosticEntry(const QString& sev, const QString& src, const QString& msg, int slave = -1)
        : timestamp(QDateTime::currentDateTime())
        , severity(sev)
        , source(src)
        , message(msg)
        , slavePosition(slave)
    {}
};

/**
 * @brief Working Counter History Entry
 */
struct WCHistoryEntry {
    QDateTime timestamp;
    int expected;
    int actual;

    WCHistoryEntry(int exp = 0, int act = 0)
        : timestamp(QDateTime::currentDateTime())
        , expected(exp)
        , actual(act)
    {}
};

/**
 * @brief State Change Entry
 */
struct StateChangeEntry {
    QDateTime timestamp;
    int slavePosition;
    EtherCATState oldState;
    EtherCATState newState;
    bool success;

    StateChangeEntry(int pos = 0, EtherCATState old = EtherCATState::NONE,
                     EtherCATState newSt = EtherCATState::NONE, bool succ = true)
        : timestamp(QDateTime::currentDateTime())
        , slavePosition(pos)
        , oldState(old)
        , newState(newSt)
        , success(succ)
    {}
};

/**
 * @brief Network Statistics
 */
struct NetworkStatistics {
    int totalCycles;
    int successfulCycles;
    int wcErrors;
    int stateErrors;
    int communicationErrors;
    double averageCycleTime;
    double maxCycleTime;
    double minCycleTime;
    QDateTime startTime;

    NetworkStatistics()
        : totalCycles(0)
        , successfulCycles(0)
        , wcErrors(0)
        , stateErrors(0)
        , communicationErrors(0)
        , averageCycleTime(0.0)
        , maxCycleTime(0.0)
        , minCycleTime(999999.0)
        , startTime(QDateTime::currentDateTime())
    {}

    void reset() {
        totalCycles = 0;
        successfulCycles = 0;
        wcErrors = 0;
        stateErrors = 0;
        communicationErrors = 0;
        averageCycleTime = 0.0;
        maxCycleTime = 0.0;
        minCycleTime = 999999.0;
        startTime = QDateTime::currentDateTime();
    }
};

/**
 * @brief Diagnostic Widget
 *
 * Displays comprehensive diagnostic information:
 * - Real-time error log
 * - Working counter monitoring
 * - State change history
 * - Network statistics
 */
class DiagnosticWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DiagnosticWidget(EtherCATMaster* master, QWidget* parent = nullptr);
    ~DiagnosticWidget();

    /**
     * @brief Add diagnostic entry
     */
    void addEntry(const DiagnosticEntry& entry);

    /**
     * @brief Add working counter event
     */
    void addWCEvent(int expected, int actual);

    /**
     * @brief Add state change event
     */
    void addStateChange(int slavePosition, EtherCATState oldState,
                       EtherCATState newState, bool success);

    /**
     * @brief Clear all logs
     */
    void clearLogs();

    /**
     * @brief Export logs to file
     */
    void exportLogs(const QString& filePath);

public slots:
    void startMonitoring();
    void stopMonitoring();

private slots:
    void onUpdateStatistics();
    void onClearLogs();
    void onExportLogs();
    void onFilterChanged(int index);

private:
    void setupUI();
    void setupConnections();
    void updateStatisticsDisplay();
    void updateLogTable();
    void updateWCHistoryTable();
    void updateStateHistoryTable();
    QString severityToColor(const QString& severity);

    // UI Components
    QTableWidget* logTable;
    QTableWidget* wcHistoryTable;
    QTableWidget* stateHistoryTable;
    QTextEdit* statisticsText;

    QPushButton* clearButton;
    QPushButton* exportButton;
    QPushButton* startButton;
    QPushButton* stopButton;

    QComboBox* filterComboBox;

    // Statistics labels
    QLabel* totalCyclesLabel;
    QLabel* successRateLabel;
    QLabel* wcErrorsLabel;
    QLabel* avgCycleTimeLabel;
    QLabel* uptimeLabel;

    // Data
    EtherCATMaster* ethercatMaster;
    QVector<DiagnosticEntry> logEntries;
    QVector<WCHistoryEntry> wcHistory;
    QVector<StateChangeEntry> stateHistory;
    NetworkStatistics statistics;

    // Monitoring
    QTimer* updateTimer;
    bool monitoring;

    // Limits
    static const int MAX_LOG_ENTRIES = 1000;
    static const int MAX_WC_HISTORY = 100;
    static const int MAX_STATE_HISTORY = 100;
};

#endif // DIAGNOSTICWIDGET_H
