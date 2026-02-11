#ifndef NETWORKCONFIG_H
#define NETWORKCONFIG_H

#include <QString>
#include <QVector>
#include <QDateTime>
#include <cstdint>

/**
 * @brief PDO Mapping Configuration
 */
struct PDOMapping {
    uint16_t index;          // PDO index
    uint8_t subIndex;        // Sub-index
    uint8_t bitLength;       // Bit length
    QString name;            // Entry name

    PDOMapping() : index(0), subIndex(0), bitLength(0) {}
};

/**
 * @brief Slave Configuration
 */
struct SlaveConfiguration {
    int position;                       // Slave position
    QString name;                       // Slave name
    uint32_t vendorId;                  // Vendor ID
    uint32_t productCode;               // Product code
    uint32_t revisionNumber;            // Revision number
    QString esiFile;                    // ESI file path (optional)

    // PDO Configuration
    QVector<PDOMapping> rxPDO;          // RxPDO (Master -> Slave)
    QVector<PDOMapping> txPDO;          // TxPDO (Slave -> Master)

    // Distributed Clocks
    bool dcEnabled;                     // DC enabled
    uint32_t dcCycleTime0;             // DC cycle time 0 (ns)
    uint32_t dcShiftTime0;             // DC shift time 0 (ns)

    // SDO Startup Configuration
    QVector<QPair<uint16_t, QByteArray>> sdoStartup; // SDO writes on startup

    SlaveConfiguration()
        : position(0)
        , vendorId(0)
        , productCode(0)
        , revisionNumber(0)
        , dcEnabled(false)
        , dcCycleTime0(0)
        , dcShiftTime0(0)
    {}
};

/**
 * @brief Network Configuration
 */
struct NetworkConfiguration {
    QString name;                       // Configuration name
    QString description;                // Description
    QString adapter;                    // Network adapter name
    QDateTime created;                  // Creation timestamp
    QDateTime modified;                 // Last modified timestamp

    int cycleTime;                      // Cycle time (microseconds)
    int priority;                       // Thread priority

    QVector<SlaveConfiguration> slaves; // Slave configurations

    NetworkConfiguration()
        : created(QDateTime::currentDateTime())
        , modified(QDateTime::currentDateTime())
        , cycleTime(1000)
        , priority(50)
    {}

    /**
     * @brief Check if configuration is valid
     */
    bool isValid() const {
        return !name.isEmpty() && !adapter.isEmpty() && !slaves.isEmpty();
    }
};

#endif // NETWORKCONFIG_H
