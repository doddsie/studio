#ifndef CONFIGDIALOG_H
#define CONFIGDIALOG_H

#include <QDialog>
#include <QPushButton>
#include <QLineEdit>
#include <QTextEdit>
#include <QListWidget>
#include <QLabel>
#include "config/configmanager.h"
#include "config/networkconfig.h"

/**
 * @brief Configuration Dialog
 *
 * Manages network configurations - load, save, create new.
 */
class ConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ConfigDialog(ConfigManager* manager, QWidget* parent = nullptr);
    ~ConfigDialog();

    /**
     * @brief Get selected configuration
     */
    NetworkConfiguration getSelectedConfiguration() const { return selectedConfig; }

    /**
     * @brief Set current network state for creating new configuration
     */
    void setCurrentNetworkState(const QVector<SlaveInfo>& slaves, const QString& adapter);

public slots:
    void refreshConfigList();
    void loadSelected();
    void saveNew();
    void deleteSelected();

signals:
    void configurationSelected(const NetworkConfiguration& config);

private slots:
    void onConfigListItemChanged();
    void onLoadClicked();
    void onSaveClicked();
    void onDeleteClicked();
    void onNewClicked();
    void onExportClicked();
    void onImportClicked();

private:
    void setupUI();
    void setupConnections();
    void updateConfigDetails(const NetworkConfiguration& config);
    void clearDetails();

    // UI Components
    QListWidget* configListWidget;
    QPushButton* loadButton;
    QPushButton* saveButton;
    QPushButton* deleteButton;
    QPushButton* newButton;
    QPushButton* exportButton;
    QPushButton* importButton;
    QPushButton* closeButton;

    // Details panel
    QLabel* nameLabel;
    QLabel* adapterLabel;
    QLabel* slaveCountLabel;
    QLabel* createdLabel;
    QLabel* modifiedLabel;
    QTextEdit* descriptionEdit;

    // For creating new config
    QLineEdit* newNameEdit;
    QTextEdit* newDescriptionEdit;

    // Data
    ConfigManager* configManager;
    NetworkConfiguration selectedConfig;
    QVector<SlaveInfo> currentSlaves;
    QString currentAdapter;
};

#endif // CONFIGDIALOG_H
