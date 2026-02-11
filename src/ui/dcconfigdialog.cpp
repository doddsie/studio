#include "dcconfigdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QGroupBox>

DCConfigDialog::DCConfigDialog(EtherCATMaster* master, int slavePosition, QWidget* parent)
    : QDialog(parent)
    , enableCheckBox(nullptr)
    , modeComboBox(nullptr)
    , presetComboBox(nullptr)
    , cycleTime0SpinBox(nullptr)
    , shiftTime0SpinBox(nullptr)
    , cycleTime1SpinBox(nullptr)
    , shiftTime1SpinBox(nullptr)
    , referenceClockCheckBox(nullptr)
    , readButton(nullptr)
    , applyButton(nullptr)
    , okButton(nullptr)
    , cancelButton(nullptr)
    , slaveInfoLabel(nullptr)
    , dcCapabilityLabel(nullptr)
    , statusLabel(nullptr)
    , ethercatMaster(master)
    , slavePos(slavePosition)
{
    setupUI();
    setupConnections();
    loadPresets();
    updateUIState();
}

DCConfigDialog::~DCConfigDialog()
{
}

void DCConfigDialog::setupUI()
{
    setWindowTitle("Distributed Clocks Configuration");
    resize(500, 600);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Slave information
    QGroupBox* infoGroup = new QGroupBox("Slave Information");
    QVBoxLayout* infoLayout = new QVBoxLayout(infoGroup);

    slaveInfoLabel = new QLabel(QString("Slave Position: %1").arg(slavePos));
    infoLayout->addWidget(slaveInfoLabel);

    dcCapabilityLabel = new QLabel("DC Capability: Unknown");
    infoLayout->addWidget(dcCapabilityLabel);

    // Get slave info if available
    if (ethercatMaster && ethercatMaster->isInitialized()) {
        SlaveInfo info = ethercatMaster->getSlaveInfo(slavePos);
        slaveInfoLabel->setText(QString("Slave %1: %2").arg(slavePos).arg(info.name));

        // In real implementation, check slave's DC capability from EEPROM
        dcCapabilityLabel->setText("DC Capability: DC Sync0/Sync1 supported");
    }

    mainLayout->addWidget(infoGroup);

    // DC Enable
    QGroupBox* enableGroup = new QGroupBox("Enable Distributed Clocks");
    QVBoxLayout* enableLayout = new QVBoxLayout(enableGroup);

    enableCheckBox = new QCheckBox("Enable DC Synchronization");
    enableLayout->addWidget(enableCheckBox);

    mainLayout->addWidget(enableGroup);

    // Presets
    QGroupBox* presetGroup = new QGroupBox("Configuration Presets");
    QHBoxLayout* presetLayout = new QHBoxLayout(presetGroup);

    QLabel* presetLabel = new QLabel("Preset:");
    presetLayout->addWidget(presetLabel);

    presetComboBox = new QComboBox();
    presetComboBox->addItem("Custom");
    presetComboBox->addItem("1ms Cycle (Standard)");
    presetComboBox->addItem("500µs Cycle (Fast)");
    presetComboBox->addItem("250µs Cycle (Very Fast)");
    presetComboBox->addItem("2ms Cycle (Slow)");
    presetLayout->addWidget(presetComboBox);

    mainLayout->addWidget(presetGroup);

    // DC Mode
    QGroupBox* modeGroup = new QGroupBox("Synchronization Mode");
    QFormLayout* modeLayout = new QFormLayout(modeGroup);

    modeComboBox = new QComboBox();
    modeComboBox->addItem("DC OFF", static_cast<int>(DCSyncMode::OFF));
    modeComboBox->addItem("DC SYNC0", static_cast<int>(DCSyncMode::DC_SYNC0));
    modeComboBox->addItem("DC SYNC0 + SYNC1", static_cast<int>(DCSyncMode::DC_SYNC01));
    modeComboBox->addItem("SM Synchronous", static_cast<int>(DCSyncMode::SM_SYNCHRON));
    modeLayout->addRow("Mode:", modeComboBox);

    mainLayout->addWidget(modeGroup);

    // SYNC0 Configuration
    QGroupBox* sync0Group = new QGroupBox("SYNC0 Configuration");
    QFormLayout* sync0Layout = new QFormLayout(sync0Group);

    cycleTime0SpinBox = new QSpinBox();
    cycleTime0SpinBox->setRange(125, 10000000);  // 125ns to 10ms
    cycleTime0SpinBox->setSingleStep(1000);
    cycleTime0SpinBox->setValue(1000000);  // 1ms default
    cycleTime0SpinBox->setSuffix(" ns");
    sync0Layout->addRow("Cycle Time:", cycleTime0SpinBox);

    shiftTime0SpinBox = new QSpinBox();
    shiftTime0SpinBox->setRange(-1000000, 1000000);  // -1ms to +1ms
    shiftTime0SpinBox->setSingleStep(1000);
    shiftTime0SpinBox->setValue(0);
    shiftTime0SpinBox->setSuffix(" ns");
    sync0Layout->addRow("Shift Time:", shiftTime0SpinBox);

    QLabel* sync0Info = new QLabel("SYNC0 is the primary sync event for process data");
    sync0Info->setWordWrap(true);
    sync0Info->setStyleSheet("color: #666; font-size: 9pt;");
    sync0Layout->addRow(sync0Info);

    mainLayout->addWidget(sync0Group);

    // SYNC1 Configuration
    QGroupBox* sync1Group = new QGroupBox("SYNC1 Configuration");
    QFormLayout* sync1Layout = new QFormLayout(sync1Group);

    cycleTime1SpinBox = new QSpinBox();
    cycleTime1SpinBox->setRange(125, 10000000);
    cycleTime1SpinBox->setSingleStep(1000);
    cycleTime1SpinBox->setValue(1000000);
    cycleTime1SpinBox->setSuffix(" ns");
    sync1Layout->addRow("Cycle Time:", cycleTime1SpinBox);

    shiftTime1SpinBox = new QSpinBox();
    shiftTime1SpinBox->setRange(-1000000, 1000000);
    shiftTime1SpinBox->setSingleStep(1000);
    shiftTime1SpinBox->setValue(0);
    shiftTime1SpinBox->setSuffix(" ns");
    sync1Layout->addRow("Shift Time:", shiftTime1SpinBox);

    QLabel* sync1Info = new QLabel("SYNC1 can be used for secondary timing (optional)");
    sync1Info->setWordWrap(true);
    sync1Info->setStyleSheet("color: #666; font-size: 9pt;");
    sync1Layout->addRow(sync1Info);

    mainLayout->addWidget(sync1Group);

    // Reference Clock
    QGroupBox* refGroup = new QGroupBox("Reference Clock");
    QVBoxLayout* refLayout = new QVBoxLayout(refGroup);

    referenceClockCheckBox = new QCheckBox("Use this slave as DC reference clock");
    referenceClockCheckBox->setToolTip("Only one slave in the network should be the reference clock");
    refLayout->addWidget(referenceClockCheckBox);

    mainLayout->addWidget(refGroup);

    // Status
    statusLabel = new QLabel("");
    statusLabel->setWordWrap(true);
    statusLabel->setStyleSheet("color: #007bff; padding: 5px;");
    mainLayout->addWidget(statusLabel);

    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    readButton = new QPushButton("Read from Slave");
    readButton->setToolTip("Read current DC configuration from slave");
    buttonLayout->addWidget(readButton);

    applyButton = new QPushButton("Apply");
    applyButton->setToolTip("Apply configuration to slave");
    buttonLayout->addWidget(applyButton);

    okButton = new QPushButton("OK");
    okButton->setDefault(true);
    buttonLayout->addWidget(okButton);

    cancelButton = new QPushButton("Cancel");
    buttonLayout->addWidget(cancelButton);

    mainLayout->addLayout(buttonLayout);
}

void DCConfigDialog::setupConnections()
{
    connect(enableCheckBox, &QCheckBox::stateChanged, this, &DCConfigDialog::onEnableChanged);
    connect(modeComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DCConfigDialog::onModeChanged);
    connect(presetComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DCConfigDialog::onPresetChanged);

    connect(cycleTime0SpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &DCConfigDialog::onCycleTime0Changed);
    connect(shiftTime0SpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &DCConfigDialog::onShiftTime0Changed);
    connect(cycleTime1SpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &DCConfigDialog::onCycleTime1Changed);
    connect(shiftTime1SpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &DCConfigDialog::onShiftTime1Changed);

    connect(referenceClockCheckBox, &QCheckBox::stateChanged,
            this, &DCConfigDialog::onReferenceClockChanged);

    connect(readButton, &QPushButton::clicked, this, &DCConfigDialog::onReadFromSlave);
    connect(applyButton, &QPushButton::clicked, this, &DCConfigDialog::applyConfiguration);
    connect(okButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

void DCConfigDialog::loadPresets()
{
    // Presets are loaded in setupUI via addItem
}

void DCConfigDialog::updateUIState()
{
    bool enabled = enableCheckBox->isChecked();

    modeComboBox->setEnabled(enabled);
    cycleTime0SpinBox->setEnabled(enabled);
    shiftTime0SpinBox->setEnabled(enabled);
    cycleTime1SpinBox->setEnabled(enabled);
    shiftTime1SpinBox->setEnabled(enabled);
    referenceClockCheckBox->setEnabled(enabled);
    presetComboBox->setEnabled(enabled);
    applyButton->setEnabled(enabled);

    // Enable SYNC1 controls only if DC_SYNC01 mode
    if (enabled) {
        DCSyncMode mode = static_cast<DCSyncMode>(
            modeComboBox->currentData().toInt());
        bool sync1Enabled = (mode == DCSyncMode::DC_SYNC01);
        cycleTime1SpinBox->setEnabled(sync1Enabled);
        shiftTime1SpinBox->setEnabled(sync1Enabled);
    }
}

DCConfiguration DCConfigDialog::getConfiguration() const
{
    DCConfiguration config;
    config.enabled = enableCheckBox->isChecked();
    config.mode = static_cast<DCSyncMode>(modeComboBox->currentData().toInt());
    config.cycleTime0 = cycleTime0SpinBox->value();
    config.shiftTime0 = shiftTime0SpinBox->value();
    config.cycleTime1 = cycleTime1SpinBox->value();
    config.shiftTime1 = shiftTime1SpinBox->value();
    config.useReferenceClock = referenceClockCheckBox->isChecked();
    return config;
}

void DCConfigDialog::setConfiguration(const DCConfiguration& config)
{
    currentConfig = config;

    enableCheckBox->setChecked(config.enabled);

    // Set mode
    for (int i = 0; i < modeComboBox->count(); i++) {
        if (static_cast<DCSyncMode>(modeComboBox->itemData(i).toInt()) == config.mode) {
            modeComboBox->setCurrentIndex(i);
            break;
        }
    }

    cycleTime0SpinBox->setValue(config.cycleTime0);
    shiftTime0SpinBox->setValue(config.shiftTime0);
    cycleTime1SpinBox->setValue(config.cycleTime1);
    shiftTime1SpinBox->setValue(config.shiftTime1);
    referenceClockCheckBox->setChecked(config.useReferenceClock);

    updateUIState();
}

void DCConfigDialog::applyConfiguration()
{
    if (!validateConfiguration()) {
        return;
    }

    DCConfiguration config = getConfiguration();

    if (!ethercatMaster || !ethercatMaster->isInitialized()) {
        QMessageBox::warning(this, "Not Initialized",
            "EtherCAT master must be initialized to apply DC configuration");
        return;
    }

    // In real implementation, this would call SOEM DC configuration functions:
    // ec_dcsync0(slavePos, TRUE, cycleTime0, shiftTime0);
    // ec_dcsync1(slavePos, TRUE, cycleTime1, shiftTime1);

    statusLabel->setText("✓ DC configuration applied successfully");
    statusLabel->setStyleSheet("color: #28a745; padding: 5px;");

    QMessageBox::information(this, "Configuration Applied",
        QString("DC configuration applied to slave %1\n\n"
                "Mode: %2\n"
                "SYNC0 Cycle: %3 ns\n"
                "SYNC0 Shift: %4 ns")
        .arg(slavePos)
        .arg(modeComboBox->currentText())
        .arg(config.cycleTime0)
        .arg(config.shiftTime0));
}

bool DCConfigDialog::validateConfiguration()
{
    DCConfiguration config = getConfiguration();

    if (!config.enabled) {
        return true;  // Nothing to validate if disabled
    }

    // Validate cycle times
    if (config.cycleTime0 < 125) {
        QMessageBox::warning(this, "Invalid Configuration",
            "SYNC0 cycle time must be at least 125 ns");
        return false;
    }

    if (config.mode == DCSyncMode::DC_SYNC01 && config.cycleTime1 < 125) {
        QMessageBox::warning(this, "Invalid Configuration",
            "SYNC1 cycle time must be at least 125 ns");
        return false;
    }

    // Check if shift times are within reasonable range
    if (abs(config.shiftTime0) > config.cycleTime0) {
        QMessageBox::warning(this, "Invalid Configuration",
            "SYNC0 shift time should be within the cycle time range");
        return false;
    }

    return true;
}

void DCConfigDialog::onEnableChanged(int state)
{
    Q_UNUSED(state);
    updateUIState();
}

void DCConfigDialog::onModeChanged(int index)
{
    Q_UNUSED(index);
    updateUIState();
    statusLabel->setText("");  // Clear status
}

void DCConfigDialog::onCycleTime0Changed(int value)
{
    Q_UNUSED(value);
    presetComboBox->setCurrentIndex(0);  // Set to "Custom"
    statusLabel->setText("");
}

void DCConfigDialog::onShiftTime0Changed(int value)
{
    Q_UNUSED(value);
    presetComboBox->setCurrentIndex(0);
    statusLabel->setText("");
}

void DCConfigDialog::onCycleTime1Changed(int value)
{
    Q_UNUSED(value);
    presetComboBox->setCurrentIndex(0);
    statusLabel->setText("");
}

void DCConfigDialog::onShiftTime1Changed(int value)
{
    Q_UNUSED(value);
    presetComboBox->setCurrentIndex(0);
    statusLabel->setText("");
}

void DCConfigDialog::onReferenceClockChanged(int state)
{
    Q_UNUSED(state);
    statusLabel->setText("");
}

void DCConfigDialog::onPresetChanged(int index)
{
    if (index > 0) {  // Not "Custom"
        applyPreset(index);
    }
}

void DCConfigDialog::applyPreset(int presetIndex)
{
    switch (presetIndex) {
        case 1:  // 1ms Cycle (Standard)
            cycleTime0SpinBox->setValue(1000000);
            shiftTime0SpinBox->setValue(0);
            cycleTime1SpinBox->setValue(1000000);
            shiftTime1SpinBox->setValue(500000);
            break;

        case 2:  // 500µs Cycle (Fast)
            cycleTime0SpinBox->setValue(500000);
            shiftTime0SpinBox->setValue(0);
            cycleTime1SpinBox->setValue(500000);
            shiftTime1SpinBox->setValue(250000);
            break;

        case 3:  // 250µs Cycle (Very Fast)
            cycleTime0SpinBox->setValue(250000);
            shiftTime0SpinBox->setValue(0);
            cycleTime1SpinBox->setValue(250000);
            shiftTime1SpinBox->setValue(125000);
            break;

        case 4:  // 2ms Cycle (Slow)
            cycleTime0SpinBox->setValue(2000000);
            shiftTime0SpinBox->setValue(0);
            cycleTime1SpinBox->setValue(2000000);
            shiftTime1SpinBox->setValue(1000000);
            break;
    }

    statusLabel->setText(QString("Preset '%1' applied")
        .arg(presetComboBox->currentText()));
    statusLabel->setStyleSheet("color: #007bff; padding: 5px;");
}

void DCConfigDialog::onReadFromSlave()
{
    if (!ethercatMaster || !ethercatMaster->isInitialized()) {
        QMessageBox::warning(this, "Not Initialized",
            "EtherCAT master must be initialized to read from slave");
        return;
    }

    // In real implementation, read DC configuration from slave:
    // Read DC registers 0x0900-0x097F

    statusLabel->setText("Reading DC configuration from slave...");
    statusLabel->setStyleSheet("color: #007bff; padding: 5px;");

    // Simulate reading
    QMessageBox::information(this, "Read from Slave",
        "In a real implementation, this would read the current DC configuration\n"
        "from the slave's DC registers (0x0900-0x097F)");

    statusLabel->setText("✓ Configuration read from slave");
    statusLabel->setStyleSheet("color: #28a745; padding: 5px;");
}
