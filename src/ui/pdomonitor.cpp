#include "pdomonitor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QDateTime>
#include <QRandomGenerator>

PDOMonitor::PDOMonitor(EtherCATMaster* master, QWidget *parent)
    : QDialog(parent)
    , tableView(nullptr)
    , model(nullptr)
    , ethercatMaster(master)
    , updateTimer(nullptr)
    , monitoring(false)
    , frozen(false)
    , updateRate(100)
    , updateCount(0)
{
    setupUI();
    setupConnections();
    loadPDOEntries();
}

PDOMonitor::~PDOMonitor()
{
    stopMonitoring();
}

void PDOMonitor::setupUI()
{
    setWindowTitle("PDO Monitor");
    resize(1000, 600);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Control panel
    QHBoxLayout* controlLayout = new QHBoxLayout();

    // Update rate control
    QGroupBox* rateGroup = new QGroupBox("Update Rate");
    QHBoxLayout* rateLayout = new QHBoxLayout(rateGroup);

    updateRateLabel = new QLabel("Rate:");
    rateLayout->addWidget(updateRateLabel);

    updateRateSlider = new QSlider(Qt::Horizontal);
    updateRateSlider->setRange(10, 1000);
    updateRateSlider->setValue(100);
    updateRateSlider->setTickPosition(QSlider::TicksBelow);
    updateRateSlider->setTickInterval(100);
    rateLayout->addWidget(updateRateSlider);

    updateRateSpinBox = new QSpinBox();
    updateRateSpinBox->setRange(10, 1000);
    updateRateSpinBox->setValue(100);
    updateRateSpinBox->setSuffix(" ms");
    rateLayout->addWidget(updateRateSpinBox);

    controlLayout->addWidget(rateGroup);

    // Filters
    QGroupBox* filterGroup = new QGroupBox("Filters");
    QHBoxLayout* filterLayout = new QHBoxLayout(filterGroup);

    filterLayout->addWidget(new QLabel("Slave:"));
    slaveFilterCombo = new QComboBox();
    slaveFilterCombo->addItem("All Slaves", -1);
    filterLayout->addWidget(slaveFilterCombo);

    filterLayout->addWidget(new QLabel("Direction:"));
    directionFilterCombo = new QComboBox();
    directionFilterCombo->addItem("All", -1);
    directionFilterCombo->addItem("Inputs", static_cast<int>(PDODirection::INPUT));
    directionFilterCombo->addItem("Outputs", static_cast<int>(PDODirection::OUTPUT));
    filterLayout->addWidget(directionFilterCombo);

    controlLayout->addWidget(filterGroup);

    // Buttons
    QGroupBox* buttonGroup = new QGroupBox("Controls");
    QHBoxLayout* buttonLayout = new QHBoxLayout(buttonGroup);

    freezeButton = new QPushButton("Freeze");
    freezeButton->setCheckable(true);
    buttonLayout->addWidget(freezeButton);

    refreshButton = new QPushButton("Refresh");
    buttonLayout->addWidget(refreshButton);

    clearButton = new QPushButton("Clear");
    buttonLayout->addWidget(clearButton);

    exportButton = new QPushButton("Export CSV");
    buttonLayout->addWidget(exportButton);

    controlLayout->addWidget(buttonGroup);

    mainLayout->addLayout(controlLayout);

    // Table view
    tableView = new QTableView();
    model = new PDOModel(this);
    tableView->setModel(model);

    // Configure table
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setAlternatingRowColors(true);
    tableView->setSortingEnabled(false);
    tableView->verticalHeader()->setVisible(false);

    // Column widths
    tableView->setColumnWidth(PDOModel::COL_SLAVE, 60);
    tableView->setColumnWidth(PDOModel::COL_DIRECTION, 70);
    tableView->setColumnWidth(PDOModel::COL_INDEX, 80);
    tableView->setColumnWidth(PDOModel::COL_NAME, 200);
    tableView->setColumnWidth(PDOModel::COL_TYPE, 80);
    tableView->setColumnWidth(PDOModel::COL_VALUE_DEC, 100);
    tableView->setColumnWidth(PDOModel::COL_VALUE_HEX, 120);
    tableView->setColumnWidth(PDOModel::COL_VALUE_BIN, 200);

    tableView->horizontalHeader()->setStretchLastSection(true);

    mainLayout->addWidget(tableView);

    // Status bar
    QHBoxLayout* statusLayout = new QHBoxLayout();

    statusLabel = new QLabel("Status: Ready");
    statusLayout->addWidget(statusLabel);

    statusLayout->addStretch();

    entryCountLabel = new QLabel("Entries: 0");
    statusLayout->addWidget(entryCountLabel);

    updateRateLabel = new QLabel("Update: -- Hz");
    statusLayout->addWidget(updateRateLabel);

    mainLayout->addLayout(statusLayout);

    // Close button
    QHBoxLayout* closeLayout = new QHBoxLayout();
    closeLayout->addStretch();

    closeButton = new QPushButton("Close");
    closeLayout->addWidget(closeButton);

    mainLayout->addLayout(closeLayout);

    // Create update timer
    updateTimer = new QTimer(this);
    updateTimer->setInterval(updateRate);
}

void PDOMonitor::setupConnections()
{
    // Update rate
    connect(updateRateSlider, &QSlider::valueChanged,
            updateRateSpinBox, &QSpinBox::setValue);
    connect(updateRateSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            updateRateSlider, &QSlider::setValue);
    connect(updateRateSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &PDOMonitor::onUpdateRateChanged);

    // Filters
    connect(slaveFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PDOMonitor::onFilterSlaveChanged);
    connect(directionFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PDOMonitor::onFilterDirectionChanged);

    // Buttons
    connect(freezeButton, &QPushButton::toggled, this, &PDOMonitor::onFreezeToggled);
    connect(refreshButton, &QPushButton::clicked, this, &PDOMonitor::refresh);
    connect(clearButton, &QPushButton::clicked, this, &PDOMonitor::clear);
    connect(exportButton, &QPushButton::clicked, this, &PDOMonitor::exportToCSV);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    // Update timer
    connect(updateTimer, &QTimer::timeout, this, &PDOMonitor::onUpdateTimer);

    // Model
    connect(model, &PDOModel::pdoValueChanged, this, &PDOMonitor::onPDOValueChanged);
}

void PDOMonitor::loadPDOEntries()
{
    if (!ethercatMaster || !ethercatMaster->isInitialized()) {
        // Create dummy PDO entries for testing
        QVector<PDOEntry> dummyEntries;

        // Dummy input PDOs
        for (int i = 0; i < 5; i++) {
            PDOEntry entry;
            entry.slavePosition = 1;
            entry.direction = PDODirection::INPUT;
            entry.index = 0x6000 + i;
            entry.subIndex = 0;
            entry.name = QString("Input %1").arg(i);
            entry.dataType = PDODataType::UINT16;
            entry.bitLength = 16;
            entry.byteOffset = i * 2;
            entry.bitOffset = 0;
            entry.isValid = true;
            entry.rawData = QByteArray(2, 0);  // 2 bytes for UINT16
            dummyEntries.append(entry);
        }

        // Dummy output PDOs
        for (int i = 0; i < 3; i++) {
            PDOEntry entry;
            entry.slavePosition = 1;
            entry.direction = PDODirection::OUTPUT;
            entry.index = 0x7000 + i;
            entry.subIndex = 0;
            entry.name = QString("Output %1").arg(i);
            entry.dataType = PDODataType::UINT8;
            entry.bitLength = 8;
            entry.byteOffset = i;
            entry.bitOffset = 0;
            entry.isValid = true;
            entry.rawData = QByteArray(1, 0);  // 1 byte for UINT8
            dummyEntries.append(entry);
        }

        model->setPDOEntries(dummyEntries);
        entryCountLabel->setText(QString("Entries: %1").arg(dummyEntries.size()));

        // Populate slave filter
        slaveFilterCombo->addItem("Slave 1", 1);

        statusLabel->setText("Status: Dummy data (no hardware)");
        return;
    }

    // TODO: Load actual PDO entries from EtherCATMaster
    // This would involve querying the slaves for their PDO configuration
    QVector<PDOEntry> entries;

    int slaveCount = ethercatMaster->getSlaveCount();
    for (int slave = 1; slave <= slaveCount; slave++) {
        // Add slave to filter
        slaveFilterCombo->addItem(QString("Slave %1").arg(slave), slave);

        // Get slave PDO configuration
        // This is a simplified version - real implementation would
        // read PDO mapping from slave's CoE object dictionary
    }

    model->setPDOEntries(entries);
    entryCountLabel->setText(QString("Entries: %1").arg(entries.size()));
}

void PDOMonitor::startMonitoring()
{
    if (monitoring) {
        return;
    }

    updateTimer->start();
    monitoring = true;
    statusLabel->setText("Status: Monitoring");

    emit monitoringStarted();
}

void PDOMonitor::stopMonitoring()
{
    if (!monitoring) {
        return;
    }

    updateTimer->stop();
    monitoring = false;
    statusLabel->setText("Status: Stopped");

    emit monitoringStopped();
}

void PDOMonitor::setUpdateRate(int milliseconds)
{
    updateRate = milliseconds;
    updateTimer->setInterval(milliseconds);
    updateRateSpinBox->setValue(milliseconds);
    updateRateSlider->setValue(milliseconds);
}

void PDOMonitor::freeze()
{
    frozen = true;
    freezeButton->setChecked(true);
    statusLabel->setText("Status: Frozen");
}

void PDOMonitor::unfreeze()
{
    frozen = false;
    freezeButton->setChecked(false);
    statusLabel->setText(monitoring ? "Status: Monitoring" : "Status: Ready");
}

void PDOMonitor::refresh()
{
    if (!frozen) {
        updatePDOValues();
    }
}

void PDOMonitor::clear()
{
    model->clear();
    entryCountLabel->setText("Entries: 0");
    updateCount = 0;
}

void PDOMonitor::exportToCSV()
{
    QString fileName = QFileDialog::getSaveFileName(this,
        "Export PDO Data to CSV",
        QString("pdo_data_%1.csv").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")),
        "CSV Files (*.csv)");

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Failed",
            QString("Could not open file for writing: %1").arg(fileName));
        return;
    }

    QTextStream out(&file);

    // Write header
    out << "Slave,Direction,Index,Name,Type,Value (Dec),Value (Hex),Value (Bin)\n";

    // Write data
    int rowCount = model->rowCount();
    for (int row = 0; row < rowCount; row++) {
        PDOEntry entry = model->getPDOEntryAt(row);

        out << entry.slavePosition << ","
            << entry.getDirectionString() << ","
            << entry.getIdentifier() << ","
            << "\"" << entry.name << "\","
            << pdoDataTypeToString(entry.dataType) << ","
            << entry.getValueDecimal() << ","
            << entry.getValueHex() << ","
            << "\"" << entry.getValueBinary() << "\"\n";
    }

    file.close();

    statusLabel->setText(QString("Exported %1 entries to %2")
        .arg(rowCount).arg(QFileInfo(fileName).fileName()));

    QMessageBox::information(this, "Export Complete",
        QString("Successfully exported %1 PDO entries to:\n%2")
        .arg(rowCount).arg(fileName));
}

void PDOMonitor::onUpdateTimer()
{
    if (!frozen) {
        updatePDOValues();
        updateCount++;

        // Update status every 10 updates
        if (updateCount % 10 == 0) {
            updateStatusBar();
        }
    }
}

void PDOMonitor::onUpdateRateChanged(int value)
{
    setUpdateRate(value);

    double hz = 1000.0 / value;
    updateRateLabel->setText(QString("Update: %1 Hz").arg(hz, 0, 'f', 1));
}

void PDOMonitor::onFreezeToggled(bool frozen)
{
    if (frozen) {
        freeze();
    } else {
        unfreeze();
    }
}

void PDOMonitor::onFilterSlaveChanged(int index)
{
    int slavePosition = slaveFilterCombo->itemData(index).toInt();

    if (slavePosition < 0) {
        // Clear slave filter
        if (directionFilterCombo->currentData().toInt() >= 0) {
            // Keep direction filter
        } else {
            model->clearFilters();
        }
    } else {
        model->setFilterSlave(slavePosition);
    }

    entryCountLabel->setText(QString("Entries: %1").arg(model->getEntryCount()));
}

void PDOMonitor::onFilterDirectionChanged(int index)
{
    int directionValue = directionFilterCombo->itemData(index).toInt();

    if (directionValue < 0) {
        // Clear direction filter
        if (slaveFilterCombo->currentData().toInt() >= 0) {
            // Keep slave filter
        } else {
            model->clearFilters();
        }
    } else {
        PDODirection direction = static_cast<PDODirection>(directionValue);
        model->setFilterDirection(direction);
    }

    entryCountLabel->setText(QString("Entries: %1").arg(model->getEntryCount()));
}

void PDOMonitor::onPDOValueChanged(int row, const PDOEntry& entry)
{
    // User edited an output PDO value
    // Write it to the EtherCAT master

    if (!ethercatMaster || !ethercatMaster->isInitialized()) {
        statusLabel->setText("Status: Cannot write (no hardware)");
        return;
    }

    // TODO: Write to actual EtherCAT master output buffer
    // This would copy the entry.rawData to the appropriate offset
    // in the slave's output PDO buffer

    statusLabel->setText(QString("Wrote value to Slave %1 PDO %2")
        .arg(entry.slavePosition).arg(entry.getIdentifier()));

    emit pdoWritten(entry.slavePosition, entry.index, entry.subIndex, entry.rawData);
}

void PDOMonitor::updatePDOValues()
{
    if (!ethercatMaster || !ethercatMaster->isInitialized()) {
        // Update dummy data with random values for testing
        int rowCount = model->getEntryCount();
        for (int row = 0; row < rowCount; row++) {
            PDOEntry entry = model->getPDOEntryAt(row);

            if (entry.direction == PDODirection::INPUT) {
                // Simulate changing input values
                if (entry.dataType == PDODataType::UINT16) {
                    uint16_t value = static_cast<uint16_t>(QRandomGenerator::global()->bounded(1000));
                    QByteArray data(2, 0);
                    std::memcpy(data.data(), &value, 2);
                    model->updatePDOValue(row, data);
                } else if (entry.dataType == PDODataType::UINT8) {
                    uint8_t value = static_cast<uint8_t>(QRandomGenerator::global()->bounded(256));
                    QByteArray data(1, 0);
                    data[0] = value;
                    model->updatePDOValue(row, data);
                }
            }
        }
        return;
    }

    // TODO: Read actual PDO values from EtherCATMaster
    // This would read from the input/output buffers and update the model
}

void PDOMonitor::updateStatusBar()
{
    if (!frozen && monitoring) {
        double hz = 1000.0 / updateRate;
        statusLabel->setText(QString("Status: Monitoring - %1 updates").arg(updateCount));
        updateRateLabel->setText(QString("Update: %1 Hz").arg(hz, 0, 'f', 1));
    }
}
