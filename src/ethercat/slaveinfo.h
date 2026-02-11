#ifndef SLAVEINFO_H
#define SLAVEINFO_H

#include <QString>
#include <QMetaType>
#include <cstdint>

/**
 * @brief EtherCAT slave state enumeration
 * Represents the state machine states defined by the EtherCAT specification
 */
enum class EtherCATState : uint8_t {
    NONE = 0x00,
    INIT = 0x01,
    PREOP = 0x02,
    BOOT = 0x03,
    SAFEOP = 0x04,
    OP = 0x08,
    ERROR = 0x10
};

/**
 * @brief Convert EtherCAT state to human-readable string
 */
inline QString ethercatStateToString(EtherCATState state) {
    switch (state) {
        case EtherCATState::NONE:   return "NONE";
        case EtherCATState::INIT:   return "INIT";
        case EtherCATState::PREOP:  return "PREOP";
        case EtherCATState::BOOT:   return "BOOT";
        case EtherCATState::SAFEOP: return "SAFEOP";
        case EtherCATState::OP:     return "OP";
        case EtherCATState::ERROR:  return "ERROR";
        default:                    return "UNKNOWN";
    }
}

/**
 * @brief Information about an EtherCAT slave device
 * Contains all relevant data for a single slave on the network
 */
struct SlaveInfo {
    // Topology information
    uint16_t position;          // Position in the network (1-based)
    uint16_t aliasAddress;      // Configured station alias
    uint16_t physicalAddress;   // Auto-increment address

    // Device identification
    uint32_t vendorId;          // Vendor identification number
    uint32_t productCode;       // Product code
    uint32_t revisionNumber;    // Revision number
    uint32_t serialNumber;      // Serial number

    // Device description
    QString name;               // Slave name (from ESI or EEPROM)
    QString manufacturer;       // Manufacturer name

    // State information
    EtherCATState currentState; // Current state of the slave
    EtherCATState requestedState; // State requested by master
    uint16_t alStatusCode;      // Application Layer status code

    // Communication status
    bool hasError;              // True if slave has an error
    uint16_t workingCounter;    // Working counter for this slave
    bool isResponding;          // True if slave is responding

    // PDO configuration
    uint32_t inputBits;         // Number of input bits
    uint32_t outputBits;        // Number of output bits
    uint32_t inputBytes;        // Number of input bytes
    uint32_t outputBytes;       // Number of output bytes

    // CoE (CAN over EtherCAT) support
    bool coeSupported;          // True if CoE is supported
    bool sdoSupported;          // True if SDO access is supported
    bool sdoInfoSupported;      // True if SDO Info service is supported

    // FoE (File over EtherCAT) support
    bool foeSupported;          // True if FoE is supported

    // EoE (Ethernet over EtherCAT) support
    bool eoeSupported;          // True if EoE is supported

    // SoE (Servo over EtherCAT) support
    bool soeSupported;          // True if SoE is supported

    // Distributed clocks
    bool dcSupported;           // True if distributed clocks supported
    bool dc64BitSupported;      // True if 64-bit DC supported

    // Default constructor
    SlaveInfo()
        : position(0)
        , aliasAddress(0)
        , physicalAddress(0)
        , vendorId(0)
        , productCode(0)
        , revisionNumber(0)
        , serialNumber(0)
        , currentState(EtherCATState::NONE)
        , requestedState(EtherCATState::NONE)
        , alStatusCode(0)
        , hasError(false)
        , workingCounter(0)
        , isResponding(false)
        , inputBits(0)
        , outputBits(0)
        , inputBytes(0)
        , outputBytes(0)
        , coeSupported(false)
        , sdoSupported(false)
        , sdoInfoSupported(false)
        , foeSupported(false)
        , eoeSupported(false)
        , soeSupported(false)
        , dcSupported(false)
        , dc64BitSupported(false)
    {}

    /**
     * @brief Get a short description string for the slave
     */
    QString getDescription() const {
        if (!name.isEmpty()) {
            return name;
        }
        return QString("Slave %1 (0x%2:0x%3)")
            .arg(position)
            .arg(vendorId, 8, 16, QChar('0'))
            .arg(productCode, 8, 16, QChar('0'));
    }

    /**
     * @brief Check if slave is in operational state
     */
    bool isOperational() const {
        return currentState == EtherCATState::OP;
    }

    /**
     * @brief Check if slave is in safe operational state or higher
     */
    bool isSafeOperational() const {
        return currentState == EtherCATState::SAFEOP ||
               currentState == EtherCATState::OP;
    }
};

// Register with Qt meta-object system for use in signals/slots
Q_DECLARE_METATYPE(SlaveInfo)
Q_DECLARE_METATYPE(EtherCATState)

#endif // SLAVEINFO_H
