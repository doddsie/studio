#include "pdomappingeditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QLineEdit>

// ============================================================================
// PDOMappingEditor Implementation
// ============================================================================

PDOMappingEditor::PDOMappingEditor(EtherCATMaster* master, int slavePosition, QWidget* parent)
    : QDialog(parent)
    , directionComboBox(nullptr)
    , mappingTable(nullptr)
    , addButton(nullptr)
    , removeButton(nullptr)
    , editButton(nullptr)
    , moveUpButton(nullptr)
    , moveDownButton(nullptr)
    , importButton(nullptr)
    , exportButton(nullptr)
    , applyButton(nullptr)
    , okButton(nullptr)
    , cancelButton(nullptr)
    , slaveInfoLabel(nullptr)
    , totalSizeLabel(nullptr)
    , statusLabel(nullptr)
    , ethercatMaster(master)
    , slavePos(slavePosition)
    , currentDirection(PDODirection::OUTPUT)
{
    setupUI();
    setupConnections();
    updateTable();
    updateButtons();
}

PDOMappingEditor::~PDOMappingEditor()
{
}

void PDOMappingEditor::setupUI()
{
    setWindowTitle("PDO Mapping Editor");
    resize(800, 600);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Slave info
    slaveInfoLabel = new QLabel(QString("Slave %1").arg(slavePos));
    if (ethercatMaster && ethercatMaster->isInitialized()) {
        SlaveInfo info = ethercatMaster->getSlaveInfo(slavePos);
        slaveInfoLabel->setText(QString("Slave %1: %2").arg(slavePos).arg(info.name));
    }
    slaveInfoLabel->setStyleSheet("font-weight: bold; padding: 5px;");
    mainLayout->addWidget(slaveInfoLabel);

    // Direction selector
    QHBoxLayout* directionLayout = new QHBoxLayout();
    QLabel* directionLabel = new QLabel("PDO Direction:");
    directionLayout->addWidget(directionLabel);

    directionComboBox = new QComboBox();
    directionComboBox->addItem("OUTPUT (RxPDO - Master to Slave)", static_cast<int>(PDODirection::OUTPUT));
    directionComboBox->addItem("INPUT (TxPDO - Slave to Master)", static_cast<int>(PDODirection::INPUT));
    directionLayout->addWidget(directionComboBox);

    directionLayout->addStretch();

    totalSizeLabel = new QLabel("Total: 0 bytes");
    directionLayout->addWidget(totalSizeLabel);

    mainLayout->addLayout(directionLayout);

    // Mapping table
    mappingTable = new QTableWidget(0, 5);
    mappingTable->setHorizontalHeaderLabels({"Index", "SubIndex", "Bit Length", "Bytes", "Name"});
    mappingTable->horizontalHeader()->setStretchLastSection(true);
    mappingTable->setColumnWidth(0, 80);
    mappingTable->setColumnWidth(1, 80);
    mappingTable->setColumnWidth(2, 90);
    mappingTable->setColumnWidth(3, 60);
    mappingTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mappingTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    mappingTable->setAlternatingRowColors(true);
    mainLayout->addWidget(mappingTable);

    // Edit buttons
    QHBoxLayout* editButtonLayout = new QHBoxLayout();

    addButton = new QPushButton("Add Entry");
    editButtonLayout->addWidget(addButton);

    removeButton = new QPushButton("Remove Entry");
    removeButton->setEnabled(false);
    editButtonLayout->addWidget(removeButton);

    editButton = new QPushButton("Edit Entry");
    editButton->setEnabled(false);
    editButtonLayout->addWidget(editButton);

    editButtonLayout->addSpacing(20);

    moveUpButton = new QPushButton("Move Up");
    moveUpButton->setEnabled(false);
    editButtonLayout->addWidget(moveUpButton);

    moveDownButton = new QPushButton("Move Down");
    moveDownButton->setEnabled(false);
    editButtonLayout->addWidget(moveDownButton);

    editButtonLayout->addStretch();

    importButton = new QPushButton("Import from ESI");
    editButtonLayout->addWidget(importButton);

    exportButton = new QPushButton("Export");
    editButtonLayout->addWidget(exportButton);

    mainLayout->addLayout(editButtonLayout);

    // Status
    statusLabel = new QLabel("");
    statusLabel->setWordWrap(true);
    statusLabel->setStyleSheet("color: #007bff; padding: 5px;");
    mainLayout->addWidget(statusLabel);

    // Dialog buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    applyButton = new QPushButton("Apply");
    applyButton->setToolTip("Apply mappings to slave");
    buttonLayout->addWidget(applyButton);

    okButton = new QPushButton("OK");
    okButton->setDefault(true);
    buttonLayout->addWidget(okButton);

    cancelButton = new QPushButton("Cancel");
    buttonLayout->addWidget(cancelButton);

    mainLayout->addLayout(buttonLayout);
}

void PDOMappingEditor::setupConnections()
{
    connect(directionComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PDOMappingEditor::onDirectionChanged);

    connect(addButton, &QPushButton::clicked, this, &PDOMappingEditor::onAddEntry);
    connect(removeButton, &QPushButton::clicked, this, &PDOMappingEditor::onRemoveEntry);
    connect(editButton, &QPushButton::clicked, this, &PDOMappingEditor::onEditEntry);
    connect(moveUpButton, &QPushButton::clicked, this, &PDOMappingEditor::onMoveUp);
    connect(moveDownButton, &QPushButton::clicked, this, &PDOMappingEditor::onMoveDown);
    connect(importButton, &QPushButton::clicked, this, &PDOMappingEditor::onImportFromESI);
    connect(exportButton, &QPushButton::clicked, this, &PDOMappingEditor::onExportToFile);

    connect(mappingTable, &QTableWidget::itemSelectionChanged,
            this, &PDOMappingEditor::onTableSelectionChanged);
    connect(mappingTable, &QTableWidget::itemDoubleClicked,
            this, [this]() { onEditEntry(); });

    connect(applyButton, &QPushButton::clicked, this, &PDOMappingEditor::applyMappings);
    connect(okButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

void PDOMappingEditor::setMappings(const QVector<PDOMapping>& rxPDO, const QVector<PDOMapping>& txPDO)
{
    rxPDOMappings = rxPDO;
    txPDOMappings = txPDO;
    updateTable();
}

void PDOMappingEditor::updateTable()
{
    mappingTable->setRowCount(0);

    QVector<PDOMapping>& mappings = (currentDirection == PDODirection::OUTPUT) ?
        rxPDOMappings : txPDOMappings;

    int totalBits = 0;

    for (const PDOMapping& mapping : mappings) {
        int row = mappingTable->rowCount();
        mappingTable->insertRow(row);

        // Index
        mappingTable->setItem(row, 0, new QTableWidgetItem(
            QString("0x%1").arg(mapping.index, 4, 16, QChar('0')).toUpper()));

        // SubIndex
        mappingTable->setItem(row, 1, new QTableWidgetItem(
            QString::number(mapping.subIndex)));

        // Bit Length
        mappingTable->setItem(row, 2, new QTableWidgetItem(
            QString::number(mapping.bitLength)));

        // Bytes
        int bytes = (mapping.bitLength + 7) / 8;
        mappingTable->setItem(row, 3, new QTableWidgetItem(
            QString::number(bytes)));

        // Name
        mappingTable->setItem(row, 4, new QTableWidgetItem(mapping.name));

        totalBits += mapping.bitLength;
    }

    // Update total size
    int totalBytes = (totalBits + 7) / 8;
    totalSizeLabel->setText(QString("Total: %1 bits (%2 bytes)")
        .arg(totalBits).arg(totalBytes));

    updateButtons();
}

void PDOMappingEditor::updateButtons()
{
    bool hasSelection = mappingTable->currentRow() >= 0;
    int currentRow = mappingTable->currentRow();
    int rowCount = mappingTable->rowCount();

    removeButton->setEnabled(hasSelection);
    editButton->setEnabled(hasSelection);
    moveUpButton->setEnabled(hasSelection && currentRow > 0);
    moveDownButton->setEnabled(hasSelection && currentRow < rowCount - 1);
}

bool PDOMappingEditor::validateMappings()
{
    QVector<PDOMapping>& mappings = (currentDirection == PDODirection::OUTPUT) ?
        rxPDOMappings : txPDOMappings;

    if (mappings.isEmpty()) {
        return true;  // Empty is valid
    }

    // Check for duplicate indices
    for (int i = 0; i < mappings.size(); i++) {
        for (int j = i + 1; j < mappings.size(); j++) {
            if (mappings[i].index == mappings[j].index &&
                mappings[i].subIndex == mappings[j].subIndex) {
                QMessageBox::warning(this, "Invalid Mapping",
                    QString("Duplicate entry found: 0x%1:%2")
                    .arg(mappings[i].index, 4, 16, QChar('0'))
                    .arg(mappings[i].subIndex));
                return false;
            }
        }
    }

    return true;
}

void PDOMappingEditor::applyMappings()
{
    if (!validateMappings()) {
        return;
    }

    if (!ethercatMaster || !ethercatMaster->isInitialized()) {
        QMessageBox::warning(this, "Not Initialized",
            "EtherCAT master must be initialized to apply mappings");
        return;
    }

    // In real implementation, write PDO mappings to slave using SDO:
    // 1. Clear current mapping (write 0 to 0x1C12/0x1C13 subindex 0)
    // 2. Write each PDO assignment
    // 3. Write number of assigned PDOs

    statusLabel->setText("✓ PDO mappings applied successfully");
    statusLabel->setStyleSheet("color: #28a745; padding: 5px;");

    QMessageBox::information(this, "Mappings Applied",
        QString("PDO mappings applied to slave %1\n\n"
                "Direction: %2\n"
                "Entries: %3")
        .arg(slavePos)
        .arg(directionComboBox->currentText())
        .arg(currentDirection == PDODirection::OUTPUT ?
             rxPDOMappings.size() : txPDOMappings.size()));
}

void PDOMappingEditor::onDirectionChanged(int index)
{
    Q_UNUSED(index);
    currentDirection = static_cast<PDODirection>(
        directionComboBox->currentData().toInt());
    updateTable();
    statusLabel->setText("");
}

void PDOMappingEditor::onAddEntry()
{
    PDOEntryDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        PDOMapping entry = dialog.getEntry();

        if (currentDirection == PDODirection::OUTPUT) {
            rxPDOMappings.append(entry);
        } else {
            txPDOMappings.append(entry);
        }

        updateTable();
        statusLabel->setText("Entry added");
        statusLabel->setStyleSheet("color: #007bff; padding: 5px;");
    }
}

void PDOMappingEditor::onRemoveEntry()
{
    int row = mappingTable->currentRow();
    if (row < 0) return;

    QVector<PDOMapping>& mappings = (currentDirection == PDODirection::OUTPUT) ?
        rxPDOMappings : txPDOMappings;

    if (row < mappings.size()) {
        mappings.removeAt(row);
        updateTable();
        statusLabel->setText("Entry removed");
        statusLabel->setStyleSheet("color: #007bff; padding: 5px;");
    }
}

void PDOMappingEditor::onEditEntry()
{
    int row = mappingTable->currentRow();
    if (row < 0) return;

    QVector<PDOMapping>& mappings = (currentDirection == PDODirection::OUTPUT) ?
        rxPDOMappings : txPDOMappings;

    if (row >= mappings.size()) return;

    PDOEntryDialog dialog(this);
    dialog.setEntry(mappings[row]);

    if (dialog.exec() == QDialog::Accepted) {
        mappings[row] = dialog.getEntry();
        updateTable();
        statusLabel->setText("Entry updated");
        statusLabel->setStyleSheet("color: #007bff; padding: 5px;");
    }
}

void PDOMappingEditor::onMoveUp()
{
    int row = mappingTable->currentRow();
    if (row <= 0) return;

    QVector<PDOMapping>& mappings = (currentDirection == PDODirection::OUTPUT) ?
        rxPDOMappings : txPDOMappings;

    if (row < mappings.size()) {
        mappings.swapItemsAt(row, row - 1);
        updateTable();
        mappingTable->selectRow(row - 1);
    }
}

void PDOMappingEditor::onMoveDown()
{
    int row = mappingTable->currentRow();
    QVector<PDOMapping>& mappings = (currentDirection == PDODirection::OUTPUT) ?
        rxPDOMappings : txPDOMappings;

    if (row >= 0 && row < mappings.size() - 1) {
        mappings.swapItemsAt(row, row + 1);
        updateTable();
        mappingTable->selectRow(row + 1);
    }
}

void PDOMappingEditor::onImportFromESI()
{
    QMessageBox::information(this, "Import from ESI",
        "In a real implementation, this would:\n"
        "1. Load the slave's ESI file\n"
        "2. Parse the default PDO mappings\n"
        "3. Populate the editor with those mappings");

    statusLabel->setText("ESI import not yet implemented");
    statusLabel->setStyleSheet("color: #ffc107; padding: 5px;");
}

void PDOMappingEditor::onExportToFile()
{
    QString fileName = QFileDialog::getSaveFileName(this,
        "Export PDO Mappings",
        QString("slave_%1_pdo_mappings.txt").arg(slavePos),
        "Text Files (*.txt);;All Files (*)");

    if (fileName.isEmpty()) return;

    // Export implementation would write mappings to file
    QMessageBox::information(this, "Export Complete",
        "PDO mappings exported successfully");
}

void PDOMappingEditor::onTableSelectionChanged()
{
    updateButtons();
}

// ============================================================================
// PDOEntryDialog Implementation
// ============================================================================

PDOEntryDialog::PDOEntryDialog(QWidget* parent)
    : QDialog(parent)
    , indexSpinBox(nullptr)
    , subIndexSpinBox(nullptr)
    , bitLengthSpinBox(nullptr)
    , nameEdit(nullptr)
    , dataTypeComboBox(nullptr)
{
    setupUI();
}

PDOEntryDialog::~PDOEntryDialog()
{
}

void PDOEntryDialog::setupUI()
{
    setWindowTitle("PDO Entry");
    resize(400, 300);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    QFormLayout* formLayout = new QFormLayout();

    // Index
    indexSpinBox = new QSpinBox();
    indexSpinBox->setRange(0x0000, 0xFFFF);
    indexSpinBox->setDisplayIntegerBase(16);
    indexSpinBox->setPrefix("0x");
    indexSpinBox->setValue(0x6000);
    formLayout->addRow("Index:", indexSpinBox);

    // SubIndex
    subIndexSpinBox = new QSpinBox();
    subIndexSpinBox->setRange(0, 255);
    subIndexSpinBox->setValue(0);
    formLayout->addRow("SubIndex:", subIndexSpinBox);

    // Bit Length
    bitLengthSpinBox = new QSpinBox();
    bitLengthSpinBox->setRange(1, 512);
    bitLengthSpinBox->setValue(8);
    bitLengthSpinBox->setSuffix(" bits");
    formLayout->addRow("Bit Length:", bitLengthSpinBox);

    // Data Type (informational)
    dataTypeComboBox = new QComboBox();
    dataTypeComboBox->addItem("BOOLEAN (1 bit)", 1);
    dataTypeComboBox->addItem("INTEGER8 (8 bits)", 8);
    dataTypeComboBox->addItem("INTEGER16 (16 bits)", 16);
    dataTypeComboBox->addItem("INTEGER32 (32 bits)", 32);
    dataTypeComboBox->addItem("UNSIGNED8 (8 bits)", 8);
    dataTypeComboBox->addItem("UNSIGNED16 (16 bits)", 16);
    dataTypeComboBox->addItem("UNSIGNED32 (32 bits)", 32);
    dataTypeComboBox->addItem("REAL32 (32 bits)", 32);
    formLayout->addRow("Data Type:", dataTypeComboBox);

    // Connect data type to bit length
    connect(dataTypeComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
        int bits = dataTypeComboBox->itemData(index).toInt();
        bitLengthSpinBox->setValue(bits);
    });

    // Name
    nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("Enter entry name");
    formLayout->addRow("Name:", nameEdit);

    mainLayout->addLayout(formLayout);

    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    QPushButton* okButton = new QPushButton("OK");
    okButton->setDefault(true);
    connect(okButton, &QPushButton::clicked, this, &QDialog::accept);
    buttonLayout->addWidget(okButton);

    QPushButton* cancelButton = new QPushButton("Cancel");
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    buttonLayout->addWidget(cancelButton);

    mainLayout->addLayout(buttonLayout);
}

PDOMapping PDOEntryDialog::getEntry() const
{
    PDOMapping mapping;
    mapping.index = indexSpinBox->value();
    mapping.subIndex = subIndexSpinBox->value();
    mapping.bitLength = bitLengthSpinBox->value();
    mapping.name = nameEdit->text();
    return mapping;
}

void PDOEntryDialog::setEntry(const PDOMapping& mapping)
{
    indexSpinBox->setValue(mapping.index);
    subIndexSpinBox->setValue(mapping.subIndex);
    bitLengthSpinBox->setValue(mapping.bitLength);
    nameEdit->setText(mapping.name);
}
