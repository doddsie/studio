#ifndef PDOENTRY_H
#define PDOENTRY_H

#include <QString>
#include <QMetaType>
#include <cstdint>

/**
 * @brief PDO data types
 */
enum class PDODataType {
    UNKNOWN = 0,
    BOOL,
    INT8,
    UINT8,
    INT16,
    UINT16,
    INT32,
    UINT32,
    INT64,
    UINT64,
    FLOAT,
    DOUBLE,
    BYTE_ARRAY
};

/**
 * @brief Convert data type to string
 */
inline QString pdoDataTypeToString(PDODataType type) {
    switch (type) {
        case PDODataType::BOOL:       return "BOOL";
        case PDODataType::INT8:       return "INT8";
        case PDODataType::UINT8:      return "UINT8";
        case PDODataType::INT16:      return "INT16";
        case PDODataType::UINT16:     return "UINT16";
        case PDODataType::INT32:      return "INT32";
        case PDODataType::UINT32:     return "UINT32";
        case PDODataType::INT64:      return "INT64";
        case PDODataType::UINT64:     return "UINT64";
        case PDODataType::FLOAT:      return "FLOAT";
        case PDODataType::DOUBLE:     return "DOUBLE";
        case PDODataType::BYTE_ARRAY: return "BYTE[]";
        default:                      return "UNKNOWN";
    }
}

/**
 * @brief Get data type size in bytes
 */
inline int pdoDataTypeSize(PDODataType type) {
    switch (type) {
        case PDODataType::BOOL:
        case PDODataType::INT8:
        case PDODataType::UINT8:      return 1;
        case PDODataType::INT16:
        case PDODataType::UINT16:     return 2;
        case PDODataType::INT32:
        case PDODataType::UINT32:
        case PDODataType::FLOAT:      return 4;
        case PDODataType::INT64:
        case PDODataType::UINT64:
        case PDODataType::DOUBLE:     return 8;
        default:                      return 0;
    }
}

/**
 * @brief PDO direction (Input or Output)
 */
enum class PDODirection {
    INPUT,   // TxPDO - data from slave to master
    OUTPUT   // RxPDO - data from master to slave
};

/**
 * @brief Single PDO entry
 */
struct PDOEntry {
    // Identity
    uint16_t index;         // PDO index
    uint8_t subIndex;       // PDO sub-index
    QString name;           // Entry name

    // Configuration
    PDODirection direction; // Input or Output
    PDODataType dataType;   // Data type
    uint16_t bitLength;     // Bit length
    uint16_t byteOffset;    // Offset in PDO buffer
    uint8_t bitOffset;      // Bit offset within byte

    // Value
    QByteArray rawData;     // Raw data bytes

    // Metadata
    int slavePosition;      // Slave position this entry belongs to
    bool isValid;           // Entry is valid/configured

    // Default constructor
    PDOEntry()
        : index(0)
        , subIndex(0)
        , direction(PDODirection::INPUT)
        , dataType(PDODataType::UNKNOWN)
        , bitLength(0)
        , byteOffset(0)
        , bitOffset(0)
        , slavePosition(0)
        , isValid(false)
    {}

    /**
     * @brief Get value as decimal string
     */
    QString getValueDecimal() const;

    /**
     * @brief Get value as hexadecimal string
     */
    QString getValueHex() const;

    /**
     * @brief Get value as binary string
     */
    QString getValueBinary() const;

    /**
     * @brief Set value from decimal string
     */
    bool setValueFromDecimal(const QString& value);

    /**
     * @brief Get full identifier string
     */
    QString getIdentifier() const {
        return QString("0x%1:%2").arg(index, 4, 16, QChar('0')).arg(subIndex);
    }

    /**
     * @brief Get direction string
     */
    QString getDirectionString() const {
        return (direction == PDODirection::INPUT) ? "Input" : "Output";
    }
};

// Register with Qt meta-object system
Q_DECLARE_METATYPE(PDOEntry)
Q_DECLARE_METATYPE(PDODataType)
Q_DECLARE_METATYPE(PDODirection)

#endif // PDOENTRY_H
