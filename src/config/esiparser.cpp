#include "esiparser.h"
#include <QFile>
#include <QDir>
#include <QDomDocument>
#include <QDomElement>
#include <QStandardPaths>
#include <QDebug>

ESIParser::ESIParser(QObject* parent)
    : QObject(parent)
{
}

ESIParser::~ESIParser()
{
}

ESIDeviceInfo ESIParser::parseFile(const QString& filePath)
{
    clearError();

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setError(QString("Could not open ESI file: %1").arg(filePath));
        return ESIDeviceInfo();
    }

    QString xmlContent = QString::fromUtf8(file.readAll());
    file.close();

    return parseXml(xmlContent);
}

ESIDeviceInfo ESIParser::parseXml(const QString& xmlContent)
{
    clearError();

    QDomDocument doc;
    QString errorMsg;
    int errorLine, errorColumn;

    if (!doc.setContent(xmlContent, &errorMsg, &errorLine, &errorColumn)) {
        setError(QString("XML parse error at line %1, column %2: %3")
                 .arg(errorLine).arg(errorColumn).arg(errorMsg));
        return ESIDeviceInfo();
    }

    ESIDeviceInfo info;

    // Find Device element
    QDomElement root = doc.documentElement();
    if (root.tagName() != "EtherCATInfo") {
        setError("Invalid ESI file: root element must be EtherCATInfo");
        return ESIDeviceInfo();
    }

    // Navigate to Device descriptions
    QDomElement descriptions = root.firstChildElement("Descriptions");
    if (descriptions.isNull()) {
        setError("No Descriptions element found");
        return ESIDeviceInfo();
    }

    QDomElement devices = descriptions.firstChildElement("Devices");
    if (devices.isNull()) {
        setError("No Devices element found");
        return ESIDeviceInfo();
    }

    QDomElement device = devices.firstChildElement("Device");
    if (device.isNull()) {
        setError("No Device element found");
        return ESIDeviceInfo();
    }

    info = parseDeviceElement(device);

    if (!hasError()) {
        emit parseCompleted(info);
    }

    return info;
}

QStringList ESIParser::findESIFiles(const QString& directory, uint32_t vendorId, uint32_t productCode)
{
    Q_UNUSED(vendorId);
    Q_UNUSED(productCode);

    QString dir = directory.isEmpty() ? getDefaultESIDirectory() : directory;

    QDir esiDir(dir);
    if (!esiDir.exists()) {
        return QStringList();
    }

    QStringList filters;
    filters << "*.xml" << "*.esi";

    // TODO: Filter by vendorId and productCode if specified
    return esiDir.entryList(filters, QDir::Files, QDir::Name);
}

QString ESIParser::getDefaultESIDirectory()
{
    // Check common ESI file locations
    QStringList searchPaths;

#ifdef Q_OS_WIN
    searchPaths << "C:/Program Files/TwinCAT/3.1/Config/Io/EtherCAT";
    searchPaths << "C:/TwinCAT/Io/EtherCAT";
#elif defined(Q_OS_LINUX)
    searchPaths << "/usr/share/ethercat/esi";
    searchPaths << "/opt/etherlab/esi";
    searchPaths << QDir::homePath() + "/.local/share/ethercat/esi";
#elif defined(Q_OS_MAC)
    searchPaths << QDir::homePath() + "/Library/Application Support/EtherCAT/esi";
#endif

    // Add application-specific directory
    QString appDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    searchPaths << appDir + "/esi_files";

    // Return first existing directory
    for (const QString& path : searchPaths) {
        QDir dir(path);
        if (dir.exists()) {
            return path;
        }
    }

    // Create and return application-specific directory
    QString defaultDir = appDir + "/esi_files";
    QDir dir(defaultDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    return defaultDir;
}

ESIDeviceInfo ESIParser::parseDeviceElement(const QDomElement& deviceElement)
{
    ESIDeviceInfo info;

    // Parse Type information
    QDomElement typeElement = deviceElement.firstChildElement("Type");
    if (!typeElement.isNull()) {
        parseTypeElement(typeElement, info);
    }

    // Parse Name
    QDomElement nameElement = deviceElement.firstChildElement("Name");
    if (!nameElement.isNull()) {
        info.name = nameElement.text().trimmed();
    }

    // Parse GroupType
    QDomElement groupElement = deviceElement.firstChildElement("GroupType");
    if (!groupElement.isNull()) {
        info.groupType = groupElement.text().trimmed();
    }

    // Parse Mailbox protocols
    QDomElement mailboxElement = deviceElement.firstChildElement("Mailbox");
    if (!mailboxElement.isNull()) {
        parseMailboxElement(mailboxElement, info);
    }

    // Parse PDOs (simplified - real implementation would be more complex)
    QDomElement rxPdo = deviceElement.firstChildElement("RxPdo");
    while (!rxPdo.isNull()) {
        parsePDOElement(rxPdo, info.rxPDO);
        rxPdo = rxPdo.nextSiblingElement("RxPdo");
    }

    QDomElement txPdo = deviceElement.firstChildElement("TxPdo");
    while (!txPdo.isNull()) {
        parsePDOElement(txPdo, info.txPDO);
        txPdo = txPdo.nextSiblingElement("TxPdo");
    }

    return info;
}

void ESIParser::parseTypeElement(const QDomElement& typeElement, ESIDeviceInfo& info)
{
    // Parse ProductCode
    QDomElement productCodeElement = typeElement.firstChildElement("ProductCode");
    if (!productCodeElement.isNull()) {
        QString productCodeStr = productCodeElement.text().trimmed();
        info.productCode = productCodeStr.toUInt(nullptr, 0);
    }

    // Parse RevisionNo
    QDomElement revisionElement = typeElement.firstChildElement("RevisionNo");
    if (!revisionElement.isNull()) {
        QString revisionStr = revisionElement.text().trimmed();
        info.revisionNumber = revisionStr.toUInt(nullptr, 0);
    }
}

void ESIParser::parsePDOElement(const QDomElement& pdoElement, QVector<PDOMapping>& pdoList)
{
    // Parse Index
    QString indexStr = pdoElement.attribute("Index", "0");
    uint16_t index = indexStr.toUShort(nullptr, 0);

    // Parse Name
    QDomElement nameElement = pdoElement.firstChildElement("Name");
    QString pdoName = nameElement.isNull() ? QString() : nameElement.text().trimmed();

    // Parse Entries
    QDomElement entryElement = pdoElement.firstChildElement("Entry");
    while (!entryElement.isNull()) {
        PDOMapping entry;
        entry.index = index;

        // SubIndex
        QString subIndexStr = entryElement.attribute("SubIndex", "0");
        entry.subIndex = subIndexStr.toUShort(nullptr, 0);

        // BitLen
        QString bitLenStr = entryElement.attribute("BitLen", "0");
        entry.bitLength = bitLenStr.toUShort(nullptr, 0);

        // Name
        QDomElement entryNameElement = entryElement.firstChildElement("Name");
        if (!entryNameElement.isNull()) {
            entry.name = entryNameElement.text().trimmed();
        } else {
            entry.name = pdoName;
        }

        pdoList.append(entry);

        entryElement = entryElement.nextSiblingElement("Entry");
    }
}

void ESIParser::parseMailboxElement(const QDomElement& mailboxElement, ESIDeviceInfo& info)
{
    // Check for CoE
    QDomElement coeElement = mailboxElement.firstChildElement("CoE");
    info.coeSupported = !coeElement.isNull();

    // Check for FoE
    QDomElement foeElement = mailboxElement.firstChildElement("FoE");
    info.foeSupported = !foeElement.isNull();

    // Check for EoE
    QDomElement eoeElement = mailboxElement.firstChildElement("EoE");
    info.eoeSupported = !eoeElement.isNull();

    // Check for SoE
    QDomElement soeElement = mailboxElement.firstChildElement("SoE");
    info.soeSupported = !soeElement.isNull();
}

void ESIParser::setError(const QString& error)
{
    lastError = error;
    emit errorOccurred(error);
    qWarning() << "ESIParser error:" << error;
}

void ESIParser::clearError()
{
    lastError.clear();
}
