#ifndef PERFORMANCEPROFILER_H
#define PERFORMANCEPROFILER_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QTimer>
#include <QElapsedTimer>
#include <QVector>
#include <QDateTime>
#include "ethercat/ethercatmaster.h"

/**
 * @brief Performance Sample
 */
struct PerformanceSample {
    QDateTime timestamp;
    qint64 cycleTime;        // Microseconds
    int workingCounter;
    bool wcError;

    PerformanceSample()
        : cycleTime(0)
        , workingCounter(0)
        , wcError(false)
    {}

    PerformanceSample(qint64 time, int wc, bool err)
        : timestamp(QDateTime::currentDateTime())
        , cycleTime(time)
        , workingCounter(wc)
        , wcError(err)
    {}
};

/**
 * @brief Performance Statistics
 */
struct PerformanceStatistics {
    qint64 totalSamples;
    qint64 avgCycleTime;
    qint64 minCycleTime;
    qint64 maxCycleTime;
    qint64 jitter;           // Standard deviation
    qint64 wcErrors;
    double errorRate;

    PerformanceStatistics()
        : totalSamples(0)
        , avgCycleTime(0)
        , minCycleTime(999999999)
        , maxCycleTime(0)
        , jitter(0)
        , wcErrors(0)
        , errorRate(0.0)
    {}

    void reset() {
        totalSamples = 0;
        avgCycleTime = 0;
        minCycleTime = 999999999;
        maxCycleTime = 0;
        jitter = 0;
        wcErrors = 0;
        errorRate = 0.0;
    }
};

/**
 * @brief Performance Profiler
 *
 * Measures and displays real-time performance metrics:
 * - Cycle time (min, max, average, jitter)
 * - Working counter errors
 * - Error rate
 * - Performance history
 */
class PerformanceProfiler : public QWidget
{
    Q_OBJECT

public:
    explicit PerformanceProfiler(EtherCATMaster* master, QWidget* parent = nullptr);
    ~PerformanceProfiler();

    /**
     * @brief Add performance sample
     */
    void addSample(qint64 cycleTime, int wc, bool wcError);

public slots:
    void startProfiling();
    void stopProfiling();
    void resetStatistics();
    void exportResults();

private slots:
    void onUpdateDisplay();
    void onSampleRateChanged(int index);

private:
    void setupUI();
    void setupConnections();
    void updateStatistics();
    void updateDisplay();
    void updateHistoryTable();
    qint64 calculateJitter();

    // UI Components
    QLabel* statusLabel;
    QLabel* totalSamplesLabel;
    QLabel* avgCycleTimeLabel;
    QLabel* minCycleTimeLabel;
    QLabel* maxCycleTimeLabel;
    QLabel* jitterLabel;
    QLabel* wcErrorsLabel;
    QLabel* errorRateLabel;

    QPushButton* startButton;
    QPushButton* stopButton;
    QPushButton* resetButton;
    QPushButton* exportButton;

    QComboBox* sampleRateComboBox;
    QTableWidget* historyTable;

    // Data
    EtherCATMaster* ethercatMaster;
    QVector<PerformanceSample> samples;
    PerformanceStatistics stats;

    // Profiling
    QTimer* updateTimer;
    QElapsedTimer elapsedTimer;
    bool profiling;
    qint64 lastCycleTime;

    // Settings
    static const int MAX_SAMPLES = 10000;
    static const int HISTORY_DISPLAY = 100;
};

#endif // PERFORMANCEPROFILER_H
