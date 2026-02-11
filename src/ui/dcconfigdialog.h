#ifndef DCCONFIGDIALOG_H
#define DCCONFIGDIALOG_H

#include <QDialog>
#include <QCheckBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include "ethercat/ethercatmaster.h"
#include "ethercat/slaveinfo.h"

/**
 * @brief DC Sync Mode
 */
enum class DCSyncMode {
    OFF,            // DC disabled
    DC_SYNC0,       // SYNC0 event only
    DC_SYNC01,      // SYNC0 and SYNC1 events
    SM_SYNCHRON     // SM synchronous mode
};

/**
 * @brief DC Configuration
 */
struct DCConfiguration {
    bool enabled;
    DCSyncMode mode;
    uint32_t cycleTime0;      // SYNC0 cycle time in nanoseconds
    int32_t shiftTime0;       // SYNC0 shift time in nanoseconds
    uint32_t cycleTime1;      // SYNC1 cycle time in nanoseconds
    int32_t shiftTime1;       // SYNC1 shift time in nanoseconds
    bool useReferenceClock;   // Use this slave as DC reference

    DCConfiguration()
        : enabled(false)
        , mode(DCSyncMode::OFF)
        , cycleTime0(1000000)    // 1ms default
        , shiftTime0(0)
        , cycleTime1(1000000)
        , shiftTime1(0)
        , useReferenceClock(false)
    {}
};

/**
 * @brief Distributed Clocks Configuration Dialog
 *
 * Configures DC synchronization for EtherCAT slaves.
 * DC provides precise timing for synchronized motion control.
 */
class DCConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DCConfigDialog(EtherCATMaster* master, int slavePosition, QWidget* parent = nullptr);
    ~DCConfigDialog();

    /**
     * @brief Get configured DC settings
     */
    DCConfiguration getConfiguration() const;

    /**
     * @brief Set DC configuration
     */
    void setConfiguration(const DCConfiguration& config);

public slots:
    void applyConfiguration();

private slots:
    void onEnableChanged(int state);
    void onModeChanged(int index);
    void onCycleTime0Changed(int value);
    void onShiftTime0Changed(int value);
    void onCycleTime1Changed(int value);
    void onShiftTime1Changed(int value);
    void onReferenceClockChanged(int state);
    void onPresetChanged(int index);
    void onReadFromSlave();

private:
    void setupUI();
    void setupConnections();
    void updateUIState();
    void loadPresets();
    void applyPreset(int presetIndex);
    bool validateConfiguration();

    // UI Components
    QCheckBox* enableCheckBox;
    QComboBox* modeComboBox;
    QComboBox* presetComboBox;

    QSpinBox* cycleTime0SpinBox;
    QSpinBox* shiftTime0SpinBox;
    QSpinBox* cycleTime1SpinBox;
    QSpinBox* shiftTime1SpinBox;

    QCheckBox* referenceClockCheckBox;

    QPushButton* readButton;
    QPushButton* applyButton;
    QPushButton* okButton;
    QPushButton* cancelButton;

    // Information labels
    QLabel* slaveInfoLabel;
    QLabel* dcCapabilityLabel;
    QLabel* statusLabel;

    // Data
    EtherCATMaster* ethercatMaster;
    int slavePos;
    DCConfiguration currentConfig;
};

#endif // DCCONFIGDIALOG_H
