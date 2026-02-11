#include "sdoentry.h"
#include <cstring>

QString SDOEntry::getDataTypeString() const
{
    return sdoDataTypeToString(dataType);
}

QString SDOEntry::getObjectTypeString() const
{
    return sdoObjectTypeToString(objectType);
}

QString SDOEntry::getAccessString() const
{
    return sdoAccessToString(access);
}

void SDOEntry::parseValue()
{
    if (data.isEmpty()) {
        value = "";
        return;
    }

    switch (dataType) {
    case SDODataType::BOOLEAN:
        value = (data[0] != 0) ? "true" : "false";
        break;

    case SDODataType::INTEGER8:
        if (data.size() >= 1) {
            int8_t val;
            std::memcpy(&val, data.data(), 1);
            value = QString::number(val);
        }
        break;

    case SDODataType::INTEGER16:
        if (data.size() >= 2) {
            int16_t val;
            std::memcpy(&val, data.data(), 2);
            value = QString::number(val);
        }
        break;

    case SDODataType::INTEGER32:
        if (data.size() >= 4) {
            int32_t val;
            std::memcpy(&val, data.data(), 4);
            value = QString::number(val);
        }
        break;

    case SDODataType::UNSIGNED8:
        if (data.size() >= 1) {
            uint8_t val;
            std::memcpy(&val, data.data(), 1);
            value = QString::number(val);
        }
        break;

    case SDODataType::UNSIGNED16:
        if (data.size() >= 2) {
            uint16_t val;
            std::memcpy(&val, data.data(), 2);
            value = QString::number(val);
        }
        break;

    case SDODataType::UNSIGNED32:
        if (data.size() >= 4) {
            uint32_t val;
            std::memcpy(&val, data.data(), 4);
            value = QString::number(val);
        }
        break;

    case SDODataType::REAL32:
        if (data.size() >= 4) {
            float val;
            std::memcpy(&val, data.data(), 4);
            value = QString::number(val, 'f', 6);
        }
        break;

    case SDODataType::REAL64:
        if (data.size() >= 8) {
            double val;
            std::memcpy(&val, data.data(), 8);
            value = QString::number(val, 'f', 6);
        }
        break;

    case SDODataType::VISIBLE_STRING:
        value = QString::fromLatin1(data.data(), data.size());
        break;

    case SDODataType::UNICODE_STRING:
        value = QString::fromUtf16(reinterpret_cast<const char16_t*>(data.data()), data.size() / 2);
        break;

    case SDODataType::OCTET_STRING:
    case SDODataType::SDO_DOMAIN:
    default:
        // Display as hex for binary data
        value = "0x";
        for (int i = 0; i < data.size() && i < 16; i++) {
            value += QString("%1").arg((uint8_t)data[i], 2, 16, QChar('0'));
        }
        if (data.size() > 16) {
            value += "...";
        }
        break;
    }
}

bool SDOEntry::setValueFromString(const QString& valueStr)
{
    bool ok = false;

    switch (dataType) {
    case SDODataType::BOOLEAN: {
        bool val = (valueStr.toLower() == "true" || valueStr.toLower() == "1");
        data.resize(1);
        data[0] = val ? 1 : 0;
        ok = true;
        break;
    }

    case SDODataType::INTEGER8: {
        int8_t val = static_cast<int8_t>(valueStr.toShort(&ok));
        if (ok) {
            data.resize(1);
            std::memcpy(data.data(), &val, 1);
        }
        break;
    }

    case SDODataType::INTEGER16: {
        int16_t val = static_cast<int16_t>(valueStr.toShort(&ok));
        if (ok) {
            data.resize(2);
            std::memcpy(data.data(), &val, 2);
        }
        break;
    }

    case SDODataType::INTEGER32: {
        int32_t val = valueStr.toInt(&ok);
        if (ok) {
            data.resize(4);
            std::memcpy(data.data(), &val, 4);
        }
        break;
    }

    case SDODataType::UNSIGNED8: {
        uint8_t val = static_cast<uint8_t>(valueStr.toUShort(&ok));
        if (ok) {
            data.resize(1);
            std::memcpy(data.data(), &val, 1);
        }
        break;
    }

    case SDODataType::UNSIGNED16: {
        uint16_t val = valueStr.toUShort(&ok);
        if (ok) {
            data.resize(2);
            std::memcpy(data.data(), &val, 2);
        }
        break;
    }

    case SDODataType::UNSIGNED32: {
        uint32_t val = valueStr.toUInt(&ok);
        if (ok) {
            data.resize(4);
            std::memcpy(data.data(), &val, 4);
        }
        break;
    }

    case SDODataType::REAL32: {
        float val = valueStr.toFloat(&ok);
        if (ok) {
            data.resize(4);
            std::memcpy(data.data(), &val, 4);
        }
        break;
    }

    case SDODataType::REAL64: {
        double val = valueStr.toDouble(&ok);
        if (ok) {
            data.resize(8);
            std::memcpy(data.data(), &val, 8);
        }
        break;
    }

    case SDODataType::VISIBLE_STRING: {
        data = valueStr.toLatin1();
        ok = true;
        break;
    }

    default:
        ok = false;
        break;
    }

    if (ok) {
        value = valueStr;
    }

    return ok;
}

QString sdoDataTypeToString(SDODataType type)
{
    switch (type) {
    case SDODataType::BOOLEAN: return "BOOLEAN";
    case SDODataType::INTEGER8: return "INTEGER8";
    case SDODataType::INTEGER16: return "INTEGER16";
    case SDODataType::INTEGER32: return "INTEGER32";
    case SDODataType::UNSIGNED8: return "UNSIGNED8";
    case SDODataType::UNSIGNED16: return "UNSIGNED16";
    case SDODataType::UNSIGNED32: return "UNSIGNED32";
    case SDODataType::REAL32: return "REAL32";
    case SDODataType::REAL64: return "REAL64";
    case SDODataType::VISIBLE_STRING: return "VISIBLE_STRING";
    case SDODataType::OCTET_STRING: return "OCTET_STRING";
    case SDODataType::UNICODE_STRING: return "UNICODE_STRING";
    case SDODataType::SDO_DOMAIN: return "DOMAIN";
    case SDODataType::INTEGER64: return "INTEGER64";
    case SDODataType::UNSIGNED64: return "UNSIGNED64";
    default: return "UNKNOWN";
    }
}

QString sdoObjectTypeToString(SDOObjectType type)
{
    switch (type) {
    case SDOObjectType::VAR: return "VAR";
    case SDOObjectType::ARRAY: return "ARRAY";
    case SDOObjectType::RECORD: return "RECORD";
    default: return "UNKNOWN";
    }
}

QString sdoAccessToString(SDOAccess access)
{
    switch (access) {
    case SDOAccess::READ_ONLY: return "RO";
    case SDOAccess::WRITE_ONLY: return "WO";
    case SDOAccess::READ_WRITE: return "RW";
    default: return "??";
    }
}

uint32_t sdoDataTypeSize(SDODataType type)
{
    switch (type) {
    case SDODataType::BOOLEAN:
    case SDODataType::INTEGER8:
    case SDODataType::UNSIGNED8:
        return 1;
    case SDODataType::INTEGER16:
    case SDODataType::UNSIGNED16:
        return 2;
    case SDODataType::INTEGER32:
    case SDODataType::UNSIGNED32:
    case SDODataType::REAL32:
        return 4;
    case SDODataType::INTEGER64:
    case SDODataType::UNSIGNED64:
    case SDODataType::REAL64:
        return 8;
    default:
        return 0; // Variable size
    }
}
