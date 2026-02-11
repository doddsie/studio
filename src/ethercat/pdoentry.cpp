#include "pdoentry.h"
#include <QDebug>
#include <cstring>

// Register meta types
static int pdoEntryMetaTypeId = qRegisterMetaType<PDOEntry>("PDOEntry");
static int pdoDataTypeMetaTypeId = qRegisterMetaType<PDODataType>("PDODataType");
static int pdoDirectionMetaTypeId = qRegisterMetaType<PDODirection>("PDODirection");

QString PDOEntry::getValueDecimal() const
{
    if (rawData.isEmpty() || !isValid) {
        return "--";
    }

    const uint8_t* data = reinterpret_cast<const uint8_t*>(rawData.constData());

    switch (dataType) {
        case PDODataType::BOOL:
            return (*data & (1 << bitOffset)) ? "1" : "0";

        case PDODataType::INT8:
            if (rawData.size() >= 1) {
                return QString::number(*reinterpret_cast<const int8_t*>(data));
            }
            break;

        case PDODataType::UINT8:
            if (rawData.size() >= 1) {
                return QString::number(*data);
            }
            break;

        case PDODataType::INT16:
            if (rawData.size() >= 2) {
                int16_t value;
                std::memcpy(&value, data, 2);
                return QString::number(value);
            }
            break;

        case PDODataType::UINT16:
            if (rawData.size() >= 2) {
                uint16_t value;
                std::memcpy(&value, data, 2);
                return QString::number(value);
            }
            break;

        case PDODataType::INT32:
            if (rawData.size() >= 4) {
                int32_t value;
                std::memcpy(&value, data, 4);
                return QString::number(value);
            }
            break;

        case PDODataType::UINT32:
            if (rawData.size() >= 4) {
                uint32_t value;
                std::memcpy(&value, data, 4);
                return QString::number(value);
            }
            break;

        case PDODataType::INT64:
            if (rawData.size() >= 8) {
                int64_t value;
                std::memcpy(&value, data, 8);
                return QString::number(value);
            }
            break;

        case PDODataType::UINT64:
            if (rawData.size() >= 8) {
                uint64_t value;
                std::memcpy(&value, data, 8);
                return QString::number(value);
            }
            break;

        case PDODataType::FLOAT:
            if (rawData.size() >= 4) {
                float value;
                std::memcpy(&value, data, 4);
                return QString::number(value, 'f', 3);
            }
            break;

        case PDODataType::DOUBLE:
            if (rawData.size() >= 8) {
                double value;
                std::memcpy(&value, data, 8);
                return QString::number(value, 'f', 6);
            }
            break;

        case PDODataType::BYTE_ARRAY:
            return QString("%1 bytes").arg(rawData.size());

        default:
            break;
    }

    return "Error";
}

QString PDOEntry::getValueHex() const
{
    if (rawData.isEmpty() || !isValid) {
        return "--";
    }

    QString hex = "0x";
    // Display bytes in little-endian order (as stored)
    for (int i = rawData.size() - 1; i >= 0; i--) {
        hex += QString("%1").arg((uint8_t)rawData[i], 2, 16, QChar('0'));
    }

    return hex.toUpper();
}

QString PDOEntry::getValueBinary() const
{
    if (rawData.isEmpty() || !isValid) {
        return "--";
    }

    QString binary;
    const uint8_t* data = reinterpret_cast<const uint8_t*>(rawData.constData());

    // For BOOL type, show only the specific bit
    if (dataType == PDODataType::BOOL) {
        return (*data & (1 << bitOffset)) ? "1" : "0";
    }

    // For other types, show all bits
    for (int i = rawData.size() - 1; i >= 0; i--) {
        for (int bit = 7; bit >= 0; bit--) {
            binary += (data[i] & (1 << bit)) ? '1' : '0';
        }
        if (i > 0) {
            binary += ' '; // Space between bytes
        }
    }

    return binary;
}

bool PDOEntry::setValueFromDecimal(const QString& value)
{
    if (!isValid || direction != PDODirection::OUTPUT) {
        return false;
    }

    bool ok = false;

    switch (dataType) {
        case PDODataType::BOOL: {
            int val = value.toInt(&ok);
            if (ok && rawData.size() >= 1) {
                uint8_t* data = reinterpret_cast<uint8_t*>(rawData.data());
                if (val) {
                    *data |= (1 << bitOffset);
                } else {
                    *data &= ~(1 << bitOffset);
                }
                return true;
            }
            break;
        }

        case PDODataType::INT8: {
            int val = value.toInt(&ok);
            if (ok && val >= -128 && val <= 127 && rawData.size() >= 1) {
                int8_t data = static_cast<int8_t>(val);
                rawData[0] = *reinterpret_cast<uint8_t*>(&data);
                return true;
            }
            break;
        }

        case PDODataType::UINT8: {
            uint val = value.toUInt(&ok);
            if (ok && val <= 255 && rawData.size() >= 1) {
                rawData[0] = static_cast<uint8_t>(val);
                return true;
            }
            break;
        }

        case PDODataType::INT16: {
            int val = value.toInt(&ok);
            if (ok && val >= -32768 && val <= 32767 && rawData.size() >= 2) {
                int16_t data = static_cast<int16_t>(val);
                std::memcpy(rawData.data(), &data, 2);
                return true;
            }
            break;
        }

        case PDODataType::UINT16: {
            uint val = value.toUInt(&ok);
            if (ok && val <= 65535 && rawData.size() >= 2) {
                uint16_t data = static_cast<uint16_t>(val);
                std::memcpy(rawData.data(), &data, 2);
                return true;
            }
            break;
        }

        case PDODataType::INT32: {
            int val = value.toInt(&ok);
            if (ok && rawData.size() >= 4) {
                int32_t data = static_cast<int32_t>(val);
                std::memcpy(rawData.data(), &data, 4);
                return true;
            }
            break;
        }

        case PDODataType::UINT32: {
            uint val = value.toUInt(&ok);
            if (ok && rawData.size() >= 4) {
                uint32_t data = static_cast<uint32_t>(val);
                std::memcpy(rawData.data(), &data, 4);
                return true;
            }
            break;
        }

        case PDODataType::FLOAT: {
            float val = value.toFloat(&ok);
            if (ok && rawData.size() >= 4) {
                std::memcpy(rawData.data(), &val, 4);
                return true;
            }
            break;
        }

        case PDODataType::DOUBLE: {
            double val = value.toDouble(&ok);
            if (ok && rawData.size() >= 8) {
                std::memcpy(rawData.data(), &val, 8);
                return true;
            }
            break;
        }

        default:
            break;
    }

    return false;
}
