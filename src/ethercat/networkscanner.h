#ifndef NETWORKSCANNER_H
#define NETWORKSCANNER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>
#include "slaveinfo.h"

#ifdef SOEM_AVAILABLE
// Forward declaration for SOEM context
struct ecx_context;
typedef struct ecx_context ecx_contextt;
#endif

/**
 * @brief Network adapter information
 */
struct NetworkAdapter {
    QString name;           // Adapter system name (e.g., "eth0", "\\Device\\NPF_...")
    QString description;    // Human-readable description
    QString fullName;       // Combined name and description

    NetworkAdapter() = default;
    NetworkAdapter(const QString& n, const QString& d)
        : name(n), description(d), fullName(n + " - " + d) {}
};

/**
 * @brief NetworkScanner - EtherCAT network discovery
 *
 * Provides functionality for scanning EtherCAT networks, discovering slaves,
 * and retrieving network topology information.
 */
class NetworkScanner : public QObject
{
    Q_OBJECT

public:
    explicit NetworkScanner(QObject *parent = nullptr);
    ~NetworkScanner();

    /**
     * @brief Get list of available network adapters
     * @return List of network adapters that can be used for EtherCAT
     */
    static QVector<NetworkAdapter> getAvailableAdapters();

    /**
     * @brief Scan for slaves on the specified network adapter
     * @param adapterName Network adapter name to scan
     * @return List of discovered slaves, empty if scan failed
     */
    QVector<SlaveInfo> scanNetwork(const QString& adapterName);

    /**
     * @brief Get the last error message
     * @return Error message string, empty if no error
     */
    QString getLastError() const { return lastError; }

    /**
     * @brief Check if scanner has an error
     * @return True if there's an error
     */
    bool hasError() const { return !lastError.isEmpty(); }

    /**
     * @brief Get the number of slaves found in the last scan
     * @return Number of slaves
     */
    int getSlaveCount() const { return slaves.size(); }

    /**
     * @brief Get slaves discovered in the last scan
     * @return Vector of slave information
     */
    QVector<SlaveInfo> getSlaves() const { return slaves; }

signals:
    /**
     * @brief Emitted when scan starts
     * @param adapterName Network adapter being scanned
     */
    void scanStarted(const QString& adapterName);

    /**
     * @brief Emitted when a slave is discovered during scan
     * @param position Slave position on the network
     * @param info Information about the discovered slave
     */
    void slaveDiscovered(int position, const SlaveInfo& info);

    /**
     * @brief Emitted when scan completes
     * @param slaveCount Number of slaves found
     */
    void scanCompleted(int slaveCount);

    /**
     * @brief Emitted when an error occurs during scanning
     * @param error Error message
     */
    void scanError(const QString& error);

private:
    void setError(const QString& error);
    void clearError();

#ifdef SOEM_AVAILABLE
    void readSlaveInfo(ecx_contextt* context, int slave, SlaveInfo& info);
    void readEEPROMData(ecx_contextt* context, int slave, SlaveInfo& info);
    QString readSlaveNameFromEEPROM(ecx_contextt* context, int slave);
#endif

    QVector<SlaveInfo> slaves;
    QString lastError;
};

#endif // NETWORKSCANNER_H
