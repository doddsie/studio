#ifndef SDOENTRY_H
#define SDOENTRY_H

#include <QString>
#include <QByteArray>
#include <QMetaType>
#include <cstdint>

/**
 * @brief SDO data types according to CANopen specification
 */
enum class SDODataType {
    UNKNOWN = 0,
    BOOLEAN = 0x0001,
    INTEGER8 = 0x0002,
    INTEGER16 = 0x0003,
    INTEGER32 = 0x0004,
    UNSIGNED8 = 0x0005,
    UNSIGNED16 = 0x0006,
    UNSIGNED32 = 0x0007,
    REAL32 = 0x0008,
    VISIBLE_STRING = 0x0009,
    OCTET_STRING = 0x000A,
    UNICODE_STRING = 0x000B,
    SDO_DOMAIN = 0x000F,  // Renamed from DOMAIN to avoid macOS math.h conflict
    INTEGER24 = 0x0010,
    REAL64 = 0x0011,
    INTEGER40 = 0x0012,
    INTEGER48 = 0x0013,
    INTEGER56 = 0x0014,
    INTEGER64 = 0x0015,
    UNSIGNED24 = 0x0016,
    UNSIGNED40 = 0x0018,
    UNSIGNED48 = 0x0019,
    UNSIGNED56 = 0x001A,
    UNSIGNED64 = 0x001B
};

/**
 * @brief SDO object types
 */
enum class SDOObjectType {
    UNKNOWN = 0,
    VAR = 7,        // Single variable
    ARRAY = 8,      // Array of variables
    RECORD = 9      // Record (structure)
};

/**
 * @brief SDO access rights
 */
enum class SDOAccess {
    UNKNOWN = 0,
    READ_ONLY = 1,
    WRITE_ONLY = 2,
    READ_WRITE = 3
};

/**
 * @brief SDO Entry - represents a single object dictionary entry
 */
struct SDOEntry {
    uint16_t index;                 // Object index (0x0000-0xFFFF)
    uint8_t subIndex;               // Sub-index (0x00-0xFF)
    QString name;                   // Object name/description
    SDODataType dataType;           // Data type
    SDOObjectType objectType;       // Object type (VAR, ARRAY, RECORD)
    SDOAccess access;               // Access rights
    uint32_t dataSize;              // Size in bytes
    QByteArray data;                // Raw data
    QString value;                  // Formatted value string
    bool isValid;                   // Whether this entry is valid

    SDOEntry()
        : index(0)
        , subIndex(0)
        , dataType(SDODataType::UNKNOWN)
        , objectType(SDOObjectType::UNKNOWN)
        , access(SDOAccess::UNKNOWN)
        , dataSize(0)
        , isValid(false)
    {}

    /**
     * @brief Get formatted identifier string (e.g., "0x1000:00")
     */
    QString getIdentifier() const {
        return QString("0x%1:%2")
            .arg(index, 4, 16, QChar('0'))
            .arg(subIndex, 2, 16, QChar('0'))
            .toUpper();
    }

    /**
     * @brief Get data type as string
     */
    QString getDataTypeString() const;

    /**
     * @brief Get object type as string
     */
    QString getObjectTypeString() const;

    /**
     * @brief Get access rights as string
     */
    QString getAccessString() const;

    /**
     * @brief Check if writable
     */
    bool isWritable() const {
        return access == SDOAccess::WRITE_ONLY || access == SDOAccess::READ_WRITE;
    }

    /**
     * @brief Check if readable
     */
    bool isReadable() const {
        return access == SDOAccess::READ_ONLY || access == SDOAccess::READ_WRITE;
    }

    /**
     * @brief Parse data to formatted value string
     */
    void parseValue();

    /**
     * @brief Set value from string (for writing)
     */
    bool setValueFromString(const QString& valueStr);
};

// Qt meta-type registration for use in signals/slots
Q_DECLARE_METATYPE(SDOEntry)

/**
 * @brief Helper functions
 */
QString sdoDataTypeToString(SDODataType type);
QString sdoObjectTypeToString(SDOObjectType type);
QString sdoAccessToString(SDOAccess access);
uint32_t sdoDataTypeSize(SDODataType type);

#endif // SDOENTRY_H
