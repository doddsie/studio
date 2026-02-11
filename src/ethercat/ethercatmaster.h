#ifndef ETHERCATMASTER_H
#define ETHERCATMASTER_H

#include <QObject>
#include <QThread>
#include <QString>
#include <QVector>
#include <QMutex>
#include <atomic>
#include "slaveinfo.h"

#ifdef SOEM_AVAILABLE
extern "C" {
#include "soem/soem.h"
}
#endif

/**
 * @brief Worker thread for cyclic EtherCAT communication
 *
 * Runs in a separate thread to handle real-time PDO exchange
 * without blocking the GUI.
 */
class EtherCATWorker : public QObject
{
    Q_OBJECT

public:
    explicit EtherCATWorker(int cycleTimeUs = 1000);
    ~EtherCATWorker();

    void setCycleTime(int microseconds);
    int getCycleTime() const { return cycleTimeUs; }

#ifdef SOEM_AVAILABLE
    void setContext(ecx_contextt* ctx) { context = ctx; }
#endif

public slots:
    void start();
    void stop();

signals:
    void cycleCompleted(int workingCounter, qint64 cycleTime);
    void errorOccurred(const QString& error);
    void stateChanged(uint16_t slave, EtherCATState newState);

private:
    void run();

    std::atomic<bool> running;
    std::atomic<int> cycleTimeUs;
    QThread* thread;

#ifdef SOEM_AVAILABLE
    ecx_contextt* context;
#endif
};

/**
 * @brief EtherCAT Master - SOEM wrapper class
 *
 * Provides high-level interface to SOEM library with Qt integration.
 * Handles network initialization, slave configuration, state machine,
 * and cyclic communication.
 */
class EtherCATMaster : public QObject
{
    Q_OBJECT

public:
    explicit EtherCATMaster(QObject *parent = nullptr);
    ~EtherCATMaster();

    // Network initialization
    bool init(const QString& networkAdapter);
    void close();
    bool isInitialized() const { return initialized; }

    // Slave management
    int getSlaveCount() const;
    QVector<SlaveInfo> getSlaves() const;
    SlaveInfo getSlaveInfo(int position) const;

    // State machine control
    bool requestState(int slave, EtherCATState state);
    bool requestStateAll(EtherCATState state);
    EtherCATState getCurrentState(int slave) const;
    EtherCATState readState(int slave);

    // Communication control
    bool startCyclicCommunication(int cycleTimeUs = 1000);
    void stopCyclicCommunication();
    bool isCommunicating() const { return communicating; }

    // Configuration
    bool configureSlaves();
    bool mapPDOs();

    // Data access
    uint8_t* getInputData(int slave) const;
    uint8_t* getOutputData(int slave) const;
    int getInputSize(int slave) const;
    int getOutputSize(int slave) const;

    // Working counter
    int getExpectedWC() const;
    int getActualWC() const { return actualWC; }

    // Error handling
    QString getLastError() const { return lastError; }
    bool hasError() const { return !lastError.isEmpty(); }

    // Network adapter listing (static utility)
    static QStringList getAvailableAdapters();

signals:
    void slaveCountChanged(int count);
    void slaveStateChanged(int slave, EtherCATState newState);
    void communicationStarted();
    void communicationStopped();
    void errorOccurred(const QString& error);
    void workingCounterChanged(int expected, int actual);
    void cycleTimeUpdated(qint64 microseonds);

private slots:
    void onCycleCompleted(int wc, qint64 cycleTime);
    void onWorkerError(const QString& error);

private:
    void setError(const QString& error);
    void clearError();
    void updateSlaveStates();
    bool checkSlaveState(int slave, EtherCATState expectedState, int timeoutMs);

#ifdef SOEM_AVAILABLE
    void populateSlaveInfo(int slave, SlaveInfo& info);
#endif

    bool initialized;
    bool communicating;
    QString networkAdapter;
    QString lastError;

    QVector<SlaveInfo> slaves;
    mutable QMutex slavesMutex;

    int expectedWC;
    std::atomic<int> actualWC;

    EtherCATWorker* worker;
    QThread* workerThread;

#ifdef SOEM_AVAILABLE
    char IOmap[4096];  // IO map buffer for PDO data
    ecx_contextt ecx_context;  // SOEM 2.0 context
#endif
};

#endif // ETHERCATMASTER_H
