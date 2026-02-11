#include "ethercatmaster.h"
#include <QDebug>
#include <QThread>
#include <QElapsedTimer>
#include <QMutexLocker>

#ifdef SOEM_AVAILABLE
#include <cstring>
#endif

// ============================================================================
// EtherCATWorker Implementation
// ============================================================================

EtherCATWorker::EtherCATWorker(int cycleTimeUs)
    : QObject(nullptr)
    , running(false)
    , cycleTimeUs(cycleTimeUs)
    , thread(nullptr)
#ifdef SOEM_AVAILABLE
    , context(nullptr)
#endif
{
}

EtherCATWorker::~EtherCATWorker()
{
    stop();
}

void EtherCATWorker::setCycleTime(int microseconds)
{
    cycleTimeUs = microseconds;
}

void EtherCATWorker::start()
{
#ifdef SOEM_AVAILABLE
    if (running) {
        return;
    }

    running = true;
    run();
#else
    emit errorOccurred("SOEM library not available. Cannot start cyclic communication.");
#endif
}

void EtherCATWorker::stop()
{
    running = false;
    QThread::msleep(10); // Give time for loop to exit
}

void EtherCATWorker::run()
{
#ifdef SOEM_AVAILABLE
    QElapsedTimer timer;
    qint64 targetCycleTime = cycleTimeUs;

    qDebug() << "EtherCAT cyclic communication started, cycle time:" << cycleTimeUs << "us";

    while (running) {
        timer.start();

        // Send and receive process data
        ecx_send_processdata(context);
        int wc = ecx_receive_processdata(context, EC_TIMEOUTRET);

        // Emit cycle completed signal
        qint64 elapsed = timer.nsecsElapsed() / 1000; // Convert to microseconds
        emit cycleCompleted(wc, elapsed);

        // Sleep for remaining cycle time
        qint64 sleepTime = targetCycleTime - elapsed;
        if (sleepTime > 0) {
            QThread::usleep(sleepTime);
        } else if (sleepTime < -1000) {
            // Cycle overrun warning (if more than 1ms late)
            qWarning() << "Cycle time overrun:" << -sleepTime << "us";
        }
    }

    qDebug() << "EtherCAT cyclic communication stopped";
#endif
}

// ============================================================================
// EtherCATMaster Implementation
// ============================================================================

EtherCATMaster::EtherCATMaster(QObject *parent)
    : QObject(parent)
    , initialized(false)
    , communicating(false)
    , expectedWC(0)
    , actualWC(0)
    , worker(nullptr)
    , workerThread(nullptr)
{
#ifdef SOEM_AVAILABLE
    memset(IOmap, 0, sizeof(IOmap));
#endif
}

EtherCATMaster::~EtherCATMaster()
{
    close();
}

bool EtherCATMaster::init(const QString& adapter)
{
#ifdef SOEM_AVAILABLE
    if (initialized) {
        setError("Already initialized");
        return false;
    }

    clearError();
    networkAdapter = adapter;

    // Initialize SOEM context
    memset(&ecx_context, 0, sizeof(ecx_context));

    // Initialize SOEM
    qDebug() << "Initializing EtherCAT on adapter:" << adapter;

    if (ecx_init(&ecx_context, adapter.toLocal8Bit().data()) <= 0) {
        setError(QString("Failed to initialize EtherCAT on adapter: %1").arg(adapter));
        return false;
    }

    // Find and auto-configure slaves
    qDebug() << "Scanning for slaves...";
    int slaveCount = ecx_config_init(&ecx_context);

    if (slaveCount <= 0) {
        setError("No slaves found on network");
        ecx_close(&ecx_context);
        return false;
    }

    qDebug() << "Found" << slaveCount << "slaves";

    // Populate slave information
    slaves.clear();
    for (int i = 1; i <= slaveCount; i++) {
        SlaveInfo info;
        populateSlaveInfo(i, info);
        slaves.append(info);
    }

    initialized = true;
    emit slaveCountChanged(slaveCount);

    return true;

#else
    Q_UNUSED(adapter);
    setError("SOEM library not available. Cannot initialize EtherCAT.");
    return false;
#endif
}

void EtherCATMaster::close()
{
    if (communicating) {
        stopCyclicCommunication();
    }

#ifdef SOEM_AVAILABLE
    if (initialized) {
        // Request INIT state for all slaves
        ecx_context.slavelist[0].state = EC_STATE_INIT;
        ecx_writestate(&ecx_context, 0);

        // Close SOEM
        ecx_close(&ecx_context);

        qDebug() << "EtherCAT master closed";
    }
#endif

    initialized = false;
    slaves.clear();
    clearError();
}

int EtherCATMaster::getSlaveCount() const
{
#ifdef SOEM_AVAILABLE
    return initialized ? ecx_context.slavecount : 0;
#else
    return 0;
#endif
}

QVector<SlaveInfo> EtherCATMaster::getSlaves() const
{
    QMutexLocker locker(&slavesMutex);
    return slaves;
}

SlaveInfo EtherCATMaster::getSlaveInfo(int position) const
{
    QMutexLocker locker(&slavesMutex);
    if (position > 0 && position <= slaves.size()) {
        return slaves[position - 1];
    }
    return SlaveInfo();
}

bool EtherCATMaster::requestState(int slave, EtherCATState state)
{
#ifdef SOEM_AVAILABLE
    if (!initialized) {
        setError("Master not initialized");
        return false;
    }

    if (slave < 0 || slave > ecx_context.slavecount) {
        setError(QString("Invalid slave index: %1").arg(slave));
        return false;
    }

    // Map EtherCATState to ec_state
    uint16_t ecState = 0;
    switch (state) {
        case EtherCATState::INIT:   ecState = EC_STATE_INIT; break;
        case EtherCATState::PREOP:  ecState = EC_STATE_PRE_OP; break;
        case EtherCATState::BOOT:   ecState = EC_STATE_BOOT; break;
        case EtherCATState::SAFEOP: ecState = EC_STATE_SAFE_OP; break;
        case EtherCATState::OP:     ecState = EC_STATE_OPERATIONAL; break;
        default:
            setError("Invalid state requested");
            return false;
    }

    // Request state
    ecx_context.slavelist[slave].state = ecState;
    ecx_writestate(&ecx_context, slave);

    // Wait for state change (with timeout)
    if (!checkSlaveState(slave, state, 1000)) {
        setError(QString("Slave %1 failed to reach state %2")
            .arg(slave).arg(ethercatStateToString(state)));
        return false;
    }

    // Update slave info
    updateSlaveStates();

    emit slaveStateChanged(slave, state);
    return true;

#else
    Q_UNUSED(slave);
    Q_UNUSED(state);
    setError("SOEM library not available");
    return false;
#endif
}

bool EtherCATMaster::requestStateAll(EtherCATState state)
{
#ifdef SOEM_AVAILABLE
    if (!initialized) {
        setError("Master not initialized");
        return false;
    }

    uint16_t ecState = 0;
    switch (state) {
        case EtherCATState::INIT:   ecState = EC_STATE_INIT; break;
        case EtherCATState::PREOP:  ecState = EC_STATE_PRE_OP; break;
        case EtherCATState::SAFEOP: ecState = EC_STATE_SAFE_OP; break;
        case EtherCATState::OP:     ecState = EC_STATE_OPERATIONAL; break;
        default:
            setError("Invalid state requested");
            return false;
    }

    qDebug() << "Requesting state" << ethercatStateToString(state) << "for all slaves";

    // Request state for all slaves (0 = all)
    ecx_context.slavelist[0].state = ecState;
    ecx_writestate(&ecx_context, 0);

    // Wait for state change
    int timeout = 5000; // 5 seconds timeout
    ecx_statecheck(&ecx_context, 0, ecState, timeout * 1000);

    // Check if all slaves reached the state
    bool success = true;
    for (int i = 1; i <= ecx_context.slavecount; i++) {
        if (ecx_context.slavelist[i].state != ecState) {
            qWarning() << "Slave" << i << "failed to reach state"
                      << ethercatStateToString(state)
                      << "- current state:" << ecx_context.slavelist[i].state;
            success = false;
        }
    }

    updateSlaveStates();

    if (!success) {
        setError("Not all slaves reached requested state");
    }

    return success;

#else
    Q_UNUSED(state);
    setError("SOEM library not available");
    return false;
#endif
}

EtherCATState EtherCATMaster::getCurrentState(int slave) const
{
#ifdef SOEM_AVAILABLE
    if (initialized && slave > 0 && slave <= ecx_context.slavecount) {
        uint16_t state = ecx_context.slavelist[slave].state;

        if (state == EC_STATE_INIT) return EtherCATState::INIT;
        if (state == EC_STATE_PRE_OP) return EtherCATState::PREOP;
        if (state == EC_STATE_BOOT) return EtherCATState::BOOT;
        if (state == EC_STATE_SAFE_OP) return EtherCATState::SAFEOP;
        if (state == EC_STATE_OPERATIONAL) return EtherCATState::OP;
    }
#else
    Q_UNUSED(slave);
#endif

    return EtherCATState::NONE;
}

EtherCATState EtherCATMaster::readState(int slave)
{
#ifdef SOEM_AVAILABLE
    if (initialized && slave >= 0 && slave <= ecx_context.slavecount) {
        ecx_readstate(&ecx_context);
        return getCurrentState(slave);
    }
#else
    Q_UNUSED(slave);
#endif

    return EtherCATState::NONE;
}

bool EtherCATMaster::configureSlaves()
{
#ifdef SOEM_AVAILABLE
    if (!initialized) {
        setError("Master not initialized");
        return false;
    }

    qDebug() << "Configuring slaves...";

    // Configure IO mapping for group 0
    ecx_config_map_group(&ecx_context, &IOmap, 0);

    // Calculate expected working counter
    expectedWC = (ecx_context.grouplist[0].outputsWKC * 2) + ecx_context.grouplist[0].inputsWKC;
    qDebug() << "Expected working counter:" << expectedWC;

    // Configure distributed clocks (if supported)
    ecx_configdc(&ecx_context);

    qDebug() << "Slave configuration complete";
    return true;

#else
    setError("SOEM library not available");
    return false;
#endif
}

bool EtherCATMaster::mapPDOs()
{
#ifdef SOEM_AVAILABLE
    if (!initialized) {
        setError("Master not initialized");
        return false;
    }

    // PDO mapping is handled by ec_config_map in configureSlaves
    // This function is a placeholder for custom PDO mapping in future

    return true;

#else
    setError("SOEM library not available");
    return false;
#endif
}

bool EtherCATMaster::startCyclicCommunication(int cycleTimeUs)
{
    if (!initialized) {
        setError("Master not initialized");
        return false;
    }

    if (communicating) {
        setError("Communication already running");
        return false;
    }

#ifdef SOEM_AVAILABLE
    // Transition to SAFE_OP state
    if (!requestStateAll(EtherCATState::SAFEOP)) {
        return false;
    }

    // Wait for all slaves to reach SAFE_OP
    QThread::msleep(100);

    // Transition to OP state
    if (!requestStateAll(EtherCATState::OP)) {
        return false;
    }

    qDebug() << "All slaves in OP state, starting cyclic communication";

    // Create and start worker thread
    worker = new EtherCATWorker(cycleTimeUs);
    workerThread = new QThread(this);

    worker->moveToThread(workerThread);

#ifdef SOEM_AVAILABLE
    worker->setContext(&ecx_context);
#endif

    connect(workerThread, &QThread::started, worker, &EtherCATWorker::start);
    connect(worker, &EtherCATWorker::cycleCompleted, this, &EtherCATMaster::onCycleCompleted);
    connect(worker, &EtherCATWorker::errorOccurred, this, &EtherCATMaster::onWorkerError);

    workerThread->start();

    communicating = true;
    emit communicationStarted();

    return true;

#else
    Q_UNUSED(cycleTimeUs);
    setError("SOEM library not available");
    return false;
#endif
}

void EtherCATMaster::stopCyclicCommunication()
{
    if (!communicating) {
        return;
    }

    qDebug() << "Stopping cyclic communication...";

    // Stop worker
    if (worker) {
        worker->stop();
    }

    // Stop and delete thread
    if (workerThread) {
        workerThread->quit();
        workerThread->wait(1000);
        workerThread->deleteLater();
        workerThread = nullptr;
    }

    if (worker) {
        worker->deleteLater();
        worker = nullptr;
    }

#ifdef SOEM_AVAILABLE
    // Transition to SAFE_OP state
    requestStateAll(EtherCATState::SAFEOP);
#endif

    communicating = false;
    emit communicationStopped();

    qDebug() << "Cyclic communication stopped";
}

uint8_t* EtherCATMaster::getInputData(int slave) const
{
#ifdef SOEM_AVAILABLE
    if (initialized && slave > 0 && slave <= ecx_context.slavecount) {
        return ecx_context.slavelist[slave].inputs;
    }
#else
    Q_UNUSED(slave);
#endif
    return nullptr;
}

uint8_t* EtherCATMaster::getOutputData(int slave) const
{
#ifdef SOEM_AVAILABLE
    if (initialized && slave > 0 && slave <= ecx_context.slavecount) {
        return ecx_context.slavelist[slave].outputs;
    }
#else
    Q_UNUSED(slave);
#endif
    return nullptr;
}

int EtherCATMaster::getInputSize(int slave) const
{
#ifdef SOEM_AVAILABLE
    if (initialized && slave > 0 && slave <= ecx_context.slavecount) {
        return ecx_context.slavelist[slave].Ibytes;
    }
#else
    Q_UNUSED(slave);
#endif
    return 0;
}

int EtherCATMaster::getOutputSize(int slave) const
{
#ifdef SOEM_AVAILABLE
    if (initialized && slave > 0 && slave <= ecx_context.slavecount) {
        return ecx_context.slavelist[slave].Obytes;
    }
#else
    Q_UNUSED(slave);
#endif
    return 0;
}

int EtherCATMaster::getExpectedWC() const
{
    return expectedWC;
}

QStringList EtherCATMaster::getAvailableAdapters()
{
    QStringList adapters;

#ifdef SOEM_AVAILABLE
    // Get list of adapters (SOEM 2.0 API - no parameters)
    ec_adaptert* adapter = ec_find_adapters();

    while (adapter != nullptr) {
        QString adapterName = QString::fromLocal8Bit(adapter->name);
        QString adapterDesc = QString::fromLocal8Bit(adapter->desc);

        // Combine name and description
        QString fullName = adapterName;
        if (!adapterDesc.isEmpty()) {
            fullName += QString(" - %1").arg(adapterDesc);
        }

        adapters.append(fullName);
        adapter = adapter->next;
    }
#endif

    return adapters;
}

void EtherCATMaster::onCycleCompleted(int wc, qint64 cycleTime)
{
    actualWC = wc;

    // Check working counter
    if (wc != expectedWC) {
        qWarning() << "Working counter mismatch - expected:" << expectedWC << "actual:" << wc;
    }

    emit workingCounterChanged(expectedWC, wc);
    emit cycleTimeUpdated(cycleTime);
}

void EtherCATMaster::onWorkerError(const QString& error)
{
    setError(error);
}

void EtherCATMaster::setError(const QString& error)
{
    lastError = error;
    qWarning() << "EtherCAT Error:" << error;
    emit errorOccurred(error);
}

void EtherCATMaster::clearError()
{
    lastError.clear();
}

void EtherCATMaster::updateSlaveStates()
{
#ifdef SOEM_AVAILABLE
    QMutexLocker locker(&slavesMutex);

    for (int i = 1; i <= ecx_context.slavecount && i <= slaves.size(); i++) {
        uint16_t state = ecx_context.slavelist[i].state;
        EtherCATState newState = EtherCATState::NONE;

        if (state == EC_STATE_INIT) newState = EtherCATState::INIT;
        else if (state == EC_STATE_PRE_OP) newState = EtherCATState::PREOP;
        else if (state == EC_STATE_BOOT) newState = EtherCATState::BOOT;
        else if (state == EC_STATE_SAFE_OP) newState = EtherCATState::SAFEOP;
        else if (state == EC_STATE_OPERATIONAL) newState = EtherCATState::OP;

        slaves[i - 1].currentState = newState;
        slaves[i - 1].alStatusCode = ecx_context.slavelist[i].ALstatuscode;
    }
#endif
}

bool EtherCATMaster::checkSlaveState(int slave, EtherCATState expectedState, int timeoutMs)
{
#ifdef SOEM_AVAILABLE
    uint16_t ecState = 0;
    switch (expectedState) {
        case EtherCATState::INIT:   ecState = EC_STATE_INIT; break;
        case EtherCATState::PREOP:  ecState = EC_STATE_PRE_OP; break;
        case EtherCATState::BOOT:   ecState = EC_STATE_BOOT; break;
        case EtherCATState::SAFEOP: ecState = EC_STATE_SAFE_OP; break;
        case EtherCATState::OP:     ecState = EC_STATE_OPERATIONAL; break;
        default: return false;
    }

    int result = ecx_statecheck(&ecx_context, slave, ecState, timeoutMs * 1000);
    return (result == ecState);

#else
    Q_UNUSED(slave);
    Q_UNUSED(expectedState);
    Q_UNUSED(timeoutMs);
    return false;
#endif
}

#ifdef SOEM_AVAILABLE
void EtherCATMaster::populateSlaveInfo(int slave, SlaveInfo& info)
{
    if (slave < 1 || slave > ecx_context.slavecount) {
        return;
    }

    ec_slavet* s = &ecx_context.slavelist[slave];

    // Position and addressing
    info.position = slave;
    info.aliasAddress = s->aliasadr;
    info.physicalAddress = s->configadr;

    // Device identification
    info.vendorId = s->eep_man;
    info.productCode = s->eep_id;
    info.revisionNumber = s->eep_rev;
    info.serialNumber = s->eep_ser;

    // Device description
    info.name = QString::fromLocal8Bit(s->name);

    // State information
    uint16_t state = s->state;
    if (state == EC_STATE_INIT) info.currentState = EtherCATState::INIT;
    else if (state == EC_STATE_PRE_OP) info.currentState = EtherCATState::PREOP;
    else if (state == EC_STATE_BOOT) info.currentState = EtherCATState::BOOT;
    else if (state == EC_STATE_SAFE_OP) info.currentState = EtherCATState::SAFEOP;
    else if (state == EC_STATE_OPERATIONAL) info.currentState = EtherCATState::OP;

    info.alStatusCode = s->ALstatuscode;
    info.hasError = (s->state & EC_STATE_ERROR) != 0;
    info.isResponding = s->islost == 0;

    // PDO configuration
    info.inputBytes = s->Ibytes;
    info.outputBytes = s->Obytes;
    info.inputBits = s->Ibits;
    info.outputBits = s->Obits;

    // Protocol support (from CoE details)
    info.coeSupported = (s->CoEdetails & ECT_COEDET_SDOCA) != 0;
    info.sdoSupported = (s->CoEdetails & ECT_COEDET_SDOCA) != 0;
    info.sdoInfoSupported = (s->CoEdetails & ECT_COEDET_SDOINFO) != 0;
    info.foeSupported = s->FoEdetails != 0;
    info.eoeSupported = s->EoEdetails != 0;
    info.soeSupported = s->SoEdetails != 0;

    // Distributed clocks
    info.dcSupported = s->hasdc;
}
#endif
