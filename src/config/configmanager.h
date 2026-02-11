#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include "ethercat/slaveinfo.h"
#include "networkconfig.h"

/**
 * @brief Configuration Manager
 *
 * Handles loading, saving, and managing network configurations.
 * Configurations are stored as JSON files.
 */
class ConfigManager : public QObject
{
    Q_OBJECT

public:
    explicit ConfigManager(QObject* parent = nullptr);
    ~ConfigManager();

    /**
     * @brief Load configuration from file
     * @param filePath Path to configuration file
     * @return Loaded configuration, invalid if failed
     */
    NetworkConfiguration loadConfiguration(const QString& filePath);

    /**
     * @brief Save configuration to file
     * @param config Configuration to save
     * @param filePath Path to save to
     * @return True if successful
     */
    bool saveConfiguration(const NetworkConfiguration& config, const QString& filePath);

    /**
     * @brief Get list of available configurations
     * @param directory Directory to search (default: user config dir)
     * @return List of configuration file paths
     */
    QStringList getAvailableConfigurations(const QString& directory = QString());

    /**
     * @brief Export configuration to JSON string
     * @param config Configuration to export
     * @return JSON string
     */
    QString exportToJson(const NetworkConfiguration& config);

    /**
     * @brief Import configuration from JSON string
     * @param jsonString JSON string
     * @return Imported configuration
     */
    NetworkConfiguration importFromJson(const QString& jsonString);

    /**
     * @brief Get default configuration directory
     * @return Default directory path
     */
    static QString getDefaultConfigDirectory();

    /**
     * @brief Create configuration from current network state
     * @param slaves Current slaves
     * @param adapter Network adapter
     * @param name Configuration name
     * @return Created configuration
     */
    static NetworkConfiguration createFromSlaves(const QVector<SlaveInfo>& slaves,
                                                  const QString& adapter,
                                                  const QString& name);

    /**
     * @brief Get last error message
     */
    QString getLastError() const { return lastError; }

signals:
    void configurationLoaded(const NetworkConfiguration& config);
    void configurationSaved(const QString& filePath);
    void errorOccurred(const QString& error);

private:
    void setError(const QString& error);
    void clearError();

    QString lastError;
};

#endif // CONFIGMANAGER_H
