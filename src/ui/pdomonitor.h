#ifndef PDOMONITOR_H
#define PDOMONITOR_H

#include <QDialog>
#include <QTableView>
#include <QTimer>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QComboBox>
#include <QLabel>
#include "models/pdomodel.h"
#include "ethercat/ethercatmaster.h"

/**
 * @brief PDO Monitor Dialog
 *
 * Real-time monitoring and editing of Process Data Objects (PDOs).
 * Displays input and output PDOs with multiple format views.
 */
class PDOMonitor : public QDialog
{
    Q_OBJECT

public:
    explicit PDOMonitor(EtherCATMaster* master, QWidget *parent = nullptr);
    ~PDOMonitor();

    // Control methods
    void startMonitoring();
    void stopMonitoring();
    bool isMonitoring() const { return monitoring; }

    // Update rate control
    void setUpdateRate(int milliseconds);
    int getUpdateRate() const { return updateRate; }

public slots:
    void freeze();
    void unfreeze();
    void refresh();
    void clear();
    void exportToCSV();

signals:
    void monitoringStarted();
    void monitoringStopped();
    void pdoWritten(int slave, uint16_t index, uint8_t subIndex, const QByteArray& data);

private slots:
    void onUpdateTimer();
    void onUpdateRateChanged(int value);
    void onFreezeToggled(bool frozen);
    void onFilterSlaveChanged(int index);
    void onFilterDirectionChanged(int index);
    void onPDOValueChanged(int row, const PDOEntry& entry);

private:
    void setupUI();
    void setupConnections();
    void loadPDOEntries();
    void updatePDOValues();
    void updateStatusBar();

    // UI Components
    QTableView* tableView;
    PDOModel* model;

    // Controls
    QPushButton* freezeButton;
    QPushButton* refreshButton;
    QPushButton* clearButton;
    QPushButton* exportButton;
    QPushButton* closeButton;

    QSlider* updateRateSlider;
    QSpinBox* updateRateSpinBox;
    QComboBox* slaveFilterCombo;
    QComboBox* directionFilterCombo;

    QLabel* statusLabel;
    QLabel* entryCountLabel;
    QLabel* updateRateLabel;

    // Data
    EtherCATMaster* ethercatMaster;
    QTimer* updateTimer;

    bool monitoring;
    bool frozen;
    int updateRate;  // milliseconds
    int updateCount;
};

#endif // PDOMONITOR_H
