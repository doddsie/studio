#include "configmanager.h"
#include "ethercat/slaveinfo.h"
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardPaths>
#include <QDebug>

ConfigManager::ConfigManager(QObject* parent)
    : QObject(parent)
{
}

ConfigManager::~ConfigManager()
{
}

NetworkConfiguration ConfigManager::loadConfiguration(const QString& filePath)
{
    clearError();

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setError(QString("Could not open file: %1").arg(filePath));
        return NetworkConfiguration();
    }

    QByteArray data = file.readAll();
    file.close();

    QString jsonString = QString::fromUtf8(data);
    NetworkConfiguration config = importFromJson(jsonString);

    if (config.isValid()) {
        emit configurationLoaded(config);
    }

    return config;
}

bool ConfigManager::saveConfiguration(const NetworkConfiguration& config, const QString& filePath)
{
    clearError();

    if (!config.isValid()) {
        setError("Invalid configuration");
        return false;
    }

    QString jsonString = exportToJson(config);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        setError(QString("Could not open file for writing: %1").arg(filePath));
        return false;
    }

    QTextStream out(&file);
    out << jsonString;
    file.close();

    emit configurationSaved(filePath);
    return true;
}

QStringList ConfigManager::getAvailableConfigurations(const QString& directory)
{
    QString dir = directory.isEmpty() ? getDefaultConfigDirectory() : directory;

    QDir configDir(dir);
    if (!configDir.exists()) {
        return QStringList();
    }

    QStringList filters;
    filters << "*.json";

    return configDir.entryList(filters, QDir::Files, QDir::Name);
}

QString ConfigManager::exportToJson(const NetworkConfiguration& config)
{
    QJsonObject root;

    // Metadata
    root["name"] = config.name;
    root["description"] = config.description;
    root["adapter"] = config.adapter;
    root["created"] = config.created.toString(Qt::ISODate);
    root["modified"] = config.modified.toString(Qt::ISODate);
    root["cycleTime"] = config.cycleTime;
    root["priority"] = config.priority;

    // Slaves
    QJsonArray slavesArray;
    for (const SlaveConfiguration& slave : config.slaves) {
        QJsonObject slaveObj;
        slaveObj["position"] = slave.position;
        slaveObj["name"] = slave.name;
        slaveObj["vendorId"] = QString("0x%1").arg(slave.vendorId, 8, 16, QChar('0'));
        slaveObj["productCode"] = QString("0x%1").arg(slave.productCode, 8, 16, QChar('0'));
        slaveObj["revisionNumber"] = QString("0x%1").arg(slave.revisionNumber, 8, 16, QChar('0'));
        slaveObj["esiFile"] = slave.esiFile;

        // DC Configuration
        QJsonObject dcObj;
        dcObj["enabled"] = slave.dcEnabled;
        dcObj["cycleTime0"] = static_cast<qint64>(slave.dcCycleTime0);
        dcObj["shiftTime0"] = static_cast<qint64>(slave.dcShiftTime0);
        slaveObj["distributedClocks"] = dcObj;

        // RxPDO
        QJsonArray rxPDOArray;
        for (const PDOMapping& pdo : slave.rxPDO) {
            QJsonObject pdoObj;
            pdoObj["index"] = QString("0x%1").arg(pdo.index, 4, 16, QChar('0'));
            pdoObj["subIndex"] = pdo.subIndex;
            pdoObj["bitLength"] = pdo.bitLength;
            pdoObj["name"] = pdo.name;
            rxPDOArray.append(pdoObj);
        }
        slaveObj["rxPDO"] = rxPDOArray;

        // TxPDO
        QJsonArray txPDOArray;
        for (const PDOMapping& pdo : slave.txPDO) {
            QJsonObject pdoObj;
            pdoObj["index"] = QString("0x%1").arg(pdo.index, 4, 16, QChar('0'));
            pdoObj["subIndex"] = pdo.subIndex;
            pdoObj["bitLength"] = pdo.bitLength;
            pdoObj["name"] = pdo.name;
            txPDOArray.append(pdoObj);
        }
        slaveObj["txPDO"] = txPDOArray;

        // SDO Startup
        QJsonArray sdoArray;
        for (const auto& sdo : slave.sdoStartup) {
            QJsonObject sdoObj;
            sdoObj["index"] = QString("0x%1").arg(sdo.first, 4, 16, QChar('0'));
            sdoObj["data"] = QString::fromLatin1(sdo.second.toHex());
            sdoArray.append(sdoObj);
        }
        slaveObj["sdoStartup"] = sdoArray;

        slavesArray.append(slaveObj);
    }
    root["slaves"] = slavesArray;

    QJsonDocument doc(root);
    return doc.toJson(QJsonDocument::Indented);
}

NetworkConfiguration ConfigManager::importFromJson(const QString& jsonString)
{
    clearError();

    QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());
    if (doc.isNull() || !doc.isObject()) {
        setError("Invalid JSON format");
        return NetworkConfiguration();
    }

    QJsonObject root = doc.object();
    NetworkConfiguration config;

    // Metadata
    config.name = root["name"].toString();
    config.description = root["description"].toString();
    config.adapter = root["adapter"].toString();
    config.created = QDateTime::fromString(root["created"].toString(), Qt::ISODate);
    config.modified = QDateTime::fromString(root["modified"].toString(), Qt::ISODate);
    config.cycleTime = root["cycleTime"].toInt(1000);
    config.priority = root["priority"].toInt(50);

    // Slaves
    QJsonArray slavesArray = root["slaves"].toArray();
    for (const QJsonValue& slaveVal : slavesArray) {
        QJsonObject slaveObj = slaveVal.toObject();
        SlaveConfiguration slave;

        slave.position = slaveObj["position"].toInt();
        slave.name = slaveObj["name"].toString();
        slave.vendorId = slaveObj["vendorId"].toString().toUInt(nullptr, 16);
        slave.productCode = slaveObj["productCode"].toString().toUInt(nullptr, 16);
        slave.revisionNumber = slaveObj["revisionNumber"].toString().toUInt(nullptr, 16);
        slave.esiFile = slaveObj["esiFile"].toString();

        // DC Configuration
        QJsonObject dcObj = slaveObj["distributedClocks"].toObject();
        slave.dcEnabled = dcObj["enabled"].toBool();
        slave.dcCycleTime0 = dcObj["cycleTime0"].toVariant().toUInt();
        slave.dcShiftTime0 = dcObj["shiftTime0"].toVariant().toUInt();

        // RxPDO
        QJsonArray rxPDOArray = slaveObj["rxPDO"].toArray();
        for (const QJsonValue& pdoVal : rxPDOArray) {
            QJsonObject pdoObj = pdoVal.toObject();
            PDOMapping pdo;
            pdo.index = pdoObj["index"].toString().toUShort(nullptr, 16);
            pdo.subIndex = pdoObj["subIndex"].toInt();
            pdo.bitLength = pdoObj["bitLength"].toInt();
            pdo.name = pdoObj["name"].toString();
            slave.rxPDO.append(pdo);
        }

        // TxPDO
        QJsonArray txPDOArray = slaveObj["txPDO"].toArray();
        for (const QJsonValue& pdoVal : txPDOArray) {
            QJsonObject pdoObj = pdoVal.toObject();
            PDOMapping pdo;
            pdo.index = pdoObj["index"].toString().toUShort(nullptr, 16);
            pdo.subIndex = pdoObj["subIndex"].toInt();
            pdo.bitLength = pdoObj["bitLength"].toInt();
            pdo.name = pdoObj["name"].toString();
            slave.txPDO.append(pdo);
        }

        // SDO Startup
        QJsonArray sdoArray = slaveObj["sdoStartup"].toArray();
        for (const QJsonValue& sdoVal : sdoArray) {
            QJsonObject sdoObj = sdoVal.toObject();
            uint16_t index = sdoObj["index"].toString().toUShort(nullptr, 16);
            QByteArray data = QByteArray::fromHex(sdoObj["data"].toString().toLatin1());
            slave.sdoStartup.append(qMakePair(index, data));
        }

        config.slaves.append(slave);
    }

    return config;
}

QString ConfigManager::getDefaultConfigDirectory()
{
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    configDir += "/configurations";

    QDir dir(configDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    return configDir;
}

NetworkConfiguration ConfigManager::createFromSlaves(const QVector<SlaveInfo>& slaves,
                                                      const QString& adapter,
                                                      const QString& name)
{
    NetworkConfiguration config;
    config.name = name;
    config.adapter = adapter;
    config.description = QString("Configuration created from %1 slaves").arg(slaves.size());

    for (const SlaveInfo& slaveInfo : slaves) {
        SlaveConfiguration slave;
        slave.position = slaveInfo.position;
        slave.name = slaveInfo.name;
        slave.vendorId = slaveInfo.vendorId;
        slave.productCode = slaveInfo.productCode;
        slave.revisionNumber = slaveInfo.revisionNumber;

        config.slaves.append(slave);
    }

    return config;
}

void ConfigManager::setError(const QString& error)
{
    lastError = error;
    emit errorOccurred(error);
    qWarning() << "ConfigManager error:" << error;
}

void ConfigManager::clearError()
{
    lastError.clear();
}
