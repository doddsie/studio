#include "networkscanner.h"
#include <QDebug>

#ifdef SOEM_AVAILABLE
extern "C" {
#include "soem/soem.h"
}
#include <cstring>  // for memset
#endif

NetworkScanner::NetworkScanner(QObject *parent)
    : QObject(parent)
{
}

NetworkScanner::~NetworkScanner()
{
}

QVector<NetworkAdapter> NetworkScanner::getAvailableAdapters()
{
    QVector<NetworkAdapter> adapters;

#ifdef SOEM_AVAILABLE
    // Get list of adapters from SOEM (2.0 API - no parameters)
    ec_adaptert* adapter = ec_find_adapters();

    while (adapter != nullptr) {
        QString name = QString::fromLocal8Bit(adapter->name);
        QString desc = QString::fromLocal8Bit(adapter->desc);

        // Create adapter info
        NetworkAdapter adapterInfo(name, desc);
        adapters.append(adapterInfo);

        qDebug() << "Found adapter:" << adapterInfo.fullName;

        adapter = adapter->next;
    }

    if (adapters.isEmpty()) {
        qWarning() << "No network adapters found";
    }

#else
    qWarning() << "SOEM library not available - cannot enumerate adapters";

    // Add dummy adapter for testing without SOEM
    NetworkAdapter dummy("dummy0", "Dummy adapter (SOEM not available)");
    adapters.append(dummy);
#endif

    return adapters;
}

QVector<SlaveInfo> NetworkScanner::scanNetwork(const QString& adapterName)
{
    clearError();
    slaves.clear();

    emit scanStarted(adapterName);

#ifdef SOEM_AVAILABLE
    qDebug() << "Scanning network on adapter:" << adapterName;

    // Initialize SOEM context (local to this scan)
    ecx_contextt context;
    memset(&context, 0, sizeof(context));

    // Initialize SOEM on the specified adapter
    if (ecx_init(&context, adapterName.toLocal8Bit().data()) <= 0) {
        QString error = QString("Failed to initialize adapter: %1").arg(adapterName);
        setError(error);
        emit scanError(error);
        return slaves;
    }

    // Find and configure slaves
    int slaveCount = ecx_config_init(&context);

    if (slaveCount <= 0) {
        QString error = "No slaves found on network";
        setError(error);
        qDebug() << error;

        // Clean up
        ecx_close(&context);

        emit scanCompleted(0);
        return slaves;
    }

    qDebug() << "Found" << slaveCount << "slaves";

    // Read information for each slave
    for (int i = 1; i <= slaveCount; i++) {
        SlaveInfo info;
        readSlaveInfo(&context, i, info);
        readEEPROMData(&context, i, info);

        slaves.append(info);

        qDebug() << "Slave" << i << ":"
                 << info.name
                 << QString("(0x%1:0x%2)")
                    .arg(info.vendorId, 8, 16, QChar('0'))
                    .arg(info.productCode, 8, 16, QChar('0'));

        emit slaveDiscovered(i, info);
    }

    // Clean up - close the connection
    ecx_close(&context);

    emit scanCompleted(slaveCount);

#else
    Q_UNUSED(adapterName);

    QString error = "SOEM library not available - cannot scan network";
    setError(error);
    emit scanError(error);

    // Create dummy slaves for testing without SOEM
    SlaveInfo dummy;
    dummy.position = 1;
    dummy.name = "Dummy Slave (SOEM not available)";
    dummy.vendorId = 0x00000000;
    dummy.productCode = 0x00000000;
    dummy.currentState = EtherCATState::NONE;
    slaves.append(dummy);

    emit slaveDiscovered(1, dummy);
    emit scanCompleted(1);
#endif

    return slaves;
}

void NetworkScanner::setError(const QString& error)
{
    lastError = error;
    qWarning() << "NetworkScanner Error:" << error;
}

void NetworkScanner::clearError()
{
    lastError.clear();
}

#ifdef SOEM_AVAILABLE

void NetworkScanner::readSlaveInfo(ecx_contextt* context, int slave, SlaveInfo& info)
{
    if (slave < 1 || slave > context->slavecount) {
        return;
    }

    ec_slavet* s = &context->slavelist[slave];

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

    // If name is empty, try to read from EEPROM
    if (info.name.isEmpty() || info.name == "?") {
        info.name = readSlaveNameFromEEPROM(context, slave);
    }

    // If still empty, use a generic name
    if (info.name.isEmpty()) {
        info.name = QString("Slave %1").arg(slave);
    }

    // State information (will be INIT after config_init with FALSE)
    uint16_t state = s->state;
    if (state == EC_STATE_INIT) info.currentState = EtherCATState::INIT;
    else if (state == EC_STATE_PRE_OP) info.currentState = EtherCATState::PREOP;
    else if (state == EC_STATE_BOOT) info.currentState = EtherCATState::BOOT;
    else if (state == EC_STATE_SAFE_OP) info.currentState = EtherCATState::SAFEOP;
    else if (state == EC_STATE_OPERATIONAL) info.currentState = EtherCATState::OP;
    else info.currentState = EtherCATState::NONE;

    info.alStatusCode = s->ALstatuscode;
    info.hasError = (s->state & EC_STATE_ERROR) != 0;
    info.isResponding = s->islost == 0;

    // PDO configuration (may not be set yet during scan)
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

void NetworkScanner::readEEPROMData(ecx_contextt* context, int slave, SlaveInfo& info)
{
    if (slave < 1 || slave > context->slavecount) {
        return;
    }

    // Additional EEPROM data can be read here
    // For now, basic info is read in readSlaveInfo

    // Example: Read manufacturer string if available
    // This would require direct EEPROM access via ec_readeeprom functions
}

QString NetworkScanner::readSlaveNameFromEEPROM(ecx_contextt* context, int slave)
{
    if (slave < 1 || slave > context->slavecount) {
        return QString();
    }

    // TODO: Implement EEPROM name reading with SOEM 2.0 API
    // The ecx_readeeprom API has changed and requires proper implementation
    // according to ETG.2010 specification
    // For now, rely on SOEM's automatic name resolution from slave list

    Q_UNUSED(context);
    Q_UNUSED(slave);

    return QString();
}

#endif // SOEM_AVAILABLE
