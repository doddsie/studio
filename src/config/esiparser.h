#ifndef ESIPARSER_H
#define ESIPARSER_H

#include <QObject>
#include <QString>
#include <QVector>
#include <QDomElement>
#include "networkconfig.h"

/**
 * @brief ESI Device Information
 */
struct ESIDeviceInfo {
    QString name;
    QString description;
    uint32_t vendorId;
    uint32_t productCode;
    uint32_t revisionNumber;
    QString vendorName;
    QString groupType;

    // PDO Information
    QVector<PDOMapping> rxPDO;
    QVector<PDOMapping> txPDO;

    // Mailbox protocols
    bool coeSupported;
    bool foeSupported;
    bool eoeSupported;
    bool soeSupported;

    ESIDeviceInfo()
        : vendorId(0)
        , productCode(0)
        , revisionNumber(0)
        , coeSupported(false)
        , foeSupported(false)
        , eoeSupported(false)
        , soeSupported(false)
    {}
};

/**
 * @brief ESI File Parser
 *
 * Parses EtherCAT Slave Information (ESI) XML files according to ETG.2000.
 * ESI files contain device descriptions, PDO mappings, and configuration data.
 */
class ESIParser : public QObject
{
    Q_OBJECT

public:
    explicit ESIParser(QObject* parent = nullptr);
    ~ESIParser();

    /**
     * @brief Parse ESI file
     * @param filePath Path to ESI XML file
     * @return Device information, invalid if failed
     */
    ESIDeviceInfo parseFile(const QString& filePath);

    /**
     * @brief Parse ESI from XML string
     * @param xmlContent XML content
     * @return Device information
     */
    ESIDeviceInfo parseXml(const QString& xmlContent);

    /**
     * @brief Search for ESI files in directory
     * @param directory Directory to search
     * @param vendorId Optional vendor ID filter
     * @param productCode Optional product code filter
     * @return List of ESI file paths
     */
    static QStringList findESIFiles(const QString& directory,
                                     uint32_t vendorId = 0,
                                     uint32_t productCode = 0);

    /**
     * @brief Get default ESI directory
     * @return Default directory path
     */
    static QString getDefaultESIDirectory();

    /**
     * @brief Get last error message
     */
    QString getLastError() const { return lastError; }

    /**
     * @brief Check if last operation was successful
     */
    bool hasError() const { return !lastError.isEmpty(); }

signals:
    void parseCompleted(const ESIDeviceInfo& info);
    void errorOccurred(const QString& error);

private:
    void setError(const QString& error);
    void clearError();

    // XML parsing helpers
    ESIDeviceInfo parseDeviceElement(const QDomElement& deviceElement);
    void parseTypeElement(const QDomElement& typeElement, ESIDeviceInfo& info);
    void parsePDOElement(const QDomElement& pdoElement, QVector<PDOMapping>& pdoList);
    void parseMailboxElement(const QDomElement& mailboxElement, ESIDeviceInfo& info);

    QString lastError;
};

#endif // ESIPARSER_H
