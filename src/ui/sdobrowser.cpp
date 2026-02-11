#include "sdobrowser.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QFormLayout>
#include <QSplitter>
#include <QDebug>

SDOBrowser::SDOBrowser(EtherCATMaster* master, int slavePosition, QWidget* parent)
    : QDialog(parent)
    , treeView(nullptr)
    , model(nullptr)
    , ethercatMaster(master)
    , slavePosition(slavePosition)
{
    setupUI();
    setupConnections();
    loadObjectDictionary();
}

SDOBrowser::~SDOBrowser()
{
}

void SDOBrowser::setupUI()
{
    setWindowTitle(QString("SDO Browser - Slave %1").arg(slavePosition));
    resize(900, 700);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Control panel at top
    QHBoxLayout* controlLayout = new QHBoxLayout();

    QLabel* filterLabel = new QLabel("Filter:");
    controlLayout->addWidget(filterLabel);

    filterEdit = new QLineEdit();
    filterEdit->setPlaceholderText("Search by index or name...");
    controlLayout->addWidget(filterEdit);

    controlLayout->addStretch();

    refreshButton = new QPushButton("Refresh");
    controlLayout->addWidget(refreshButton);

    readAllButton = new QPushButton("Read All");
    controlLayout->addWidget(readAllButton);

    mainLayout->addLayout(controlLayout);

    // Splitter for tree and details
    QSplitter* splitter = new QSplitter(Qt::Vertical);

    // Tree view
    treeView = new QTreeView();
    model = new SDOBrowserModel(this);
    treeView->setModel(model);

    // Configure tree
    treeView->setSelectionBehavior(QAbstractItemView::SelectRows);
    treeView->setSelectionMode(QAbstractItemView::SingleSelection);
    treeView->setAlternatingRowColors(true);
    treeView->setSortingEnabled(false);
    treeView->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);

    // Column widths
    treeView->setColumnWidth(SDOBrowserModel::COL_INDEX, 100);
    treeView->setColumnWidth(SDOBrowserModel::COL_NAME, 300);
    treeView->setColumnWidth(SDOBrowserModel::COL_TYPE, 120);
    treeView->setColumnWidth(SDOBrowserModel::COL_VALUE, 200);
    treeView->setColumnWidth(SDOBrowserModel::COL_ACCESS, 80);

    splitter->addWidget(treeView);

    // Details panel
    QGroupBox* detailsGroup = new QGroupBox("Selected Entry Details");
    QFormLayout* detailsLayout = new QFormLayout(detailsGroup);

    indexLabel = new QLabel("-");
    QFont monoFont("Monospace");
    indexLabel->setFont(monoFont);
    detailsLayout->addRow("Index:", indexLabel);

    nameLabel = new QLabel("-");
    detailsLayout->addRow("Name:", nameLabel);

    typeLabel = new QLabel("-");
    detailsLayout->addRow("Type:", typeLabel);

    accessLabel = new QLabel("-");
    detailsLayout->addRow("Access:", accessLabel);

    sizeLabel = new QLabel("-");
    detailsLayout->addRow("Size:", sizeLabel);

    valueEdit = new QLineEdit();
    valueEdit->setFont(monoFont);
    valueEdit->setEnabled(false);
    detailsLayout->addRow("Value:", valueEdit);

    // Read/Write buttons
    QHBoxLayout* rwLayout = new QHBoxLayout();

    readButton = new QPushButton("Read");
    readButton->setEnabled(false);
    rwLayout->addWidget(readButton);

    writeButton = new QPushButton("Write");
    writeButton->setEnabled(false);
    rwLayout->addWidget(writeButton);

    rwLayout->addStretch();

    detailsLayout->addRow("", rwLayout);

    statusLabel = new QLabel("");
    statusLabel->setStyleSheet("QLabel { color: blue; }");
    detailsLayout->addRow("Status:", statusLabel);

    splitter->addWidget(detailsGroup);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);

    // Close button
    QHBoxLayout* closeLayout = new QHBoxLayout();
    closeLayout->addStretch();

    closeButton = new QPushButton("Close");
    closeLayout->addWidget(closeButton);

    mainLayout->addLayout(closeLayout);
}

void SDOBrowser::setupConnections()
{
    connect(treeView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &SDOBrowser::onSelectionChanged);

    connect(model, &SDOBrowserModel::entryModified,
            this, &SDOBrowser::onEntryModified);

    connect(readButton, &QPushButton::clicked, this, &SDOBrowser::onReadClicked);
    connect(writeButton, &QPushButton::clicked, this, &SDOBrowser::onWriteClicked);
    connect(refreshButton, &QPushButton::clicked, this, &SDOBrowser::onRefreshClicked);
    connect(readAllButton, &QPushButton::clicked, this, &SDOBrowser::readAll);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    connect(filterEdit, &QLineEdit::textChanged, this, &SDOBrowser::onFilterTextChanged);
}

void SDOBrowser::loadObjectDictionary()
{
    // Create dummy object dictionary for testing
    // In real implementation, this would read from the slave's CoE dictionary

    entries.clear();

    // Device type (0x1000)
    SDOEntry deviceType;
    deviceType.index = 0x1000;
    deviceType.subIndex = 0;
    deviceType.name = "Device Type";
    deviceType.dataType = SDODataType::UNSIGNED32;
    deviceType.objectType = SDOObjectType::VAR;
    deviceType.access = SDOAccess::READ_ONLY;
    deviceType.dataSize = 4;
    deviceType.isValid = true;
    entries.append(deviceType);

    // Device name (0x1008)
    SDOEntry deviceName;
    deviceName.index = 0x1008;
    deviceName.subIndex = 0;
    deviceName.name = "Device Name";
    deviceName.dataType = SDODataType::VISIBLE_STRING;
    deviceName.objectType = SDOObjectType::VAR;
    deviceName.access = SDOAccess::READ_ONLY;
    deviceName.dataSize = 32;
    deviceName.isValid = true;
    entries.append(deviceName);

    // Hardware version (0x1009)
    SDOEntry hwVersion;
    hwVersion.index = 0x1009;
    hwVersion.subIndex = 0;
    hwVersion.name = "Hardware Version";
    hwVersion.dataType = SDODataType::VISIBLE_STRING;
    hwVersion.objectType = SDOObjectType::VAR;
    hwVersion.access = SDOAccess::READ_ONLY;
    hwVersion.dataSize = 16;
    hwVersion.isValid = true;
    entries.append(hwVersion);

    // Software version (0x100A)
    SDOEntry swVersion;
    swVersion.index = 0x100A;
    swVersion.subIndex = 0;
    swVersion.name = "Software Version";
    swVersion.dataType = SDODataType::VISIBLE_STRING;
    swVersion.objectType = SDOObjectType::VAR;
    swVersion.access = SDOAccess::READ_ONLY;
    swVersion.dataSize = 16;
    swVersion.isValid = true;
    entries.append(swVersion);

    // Test writable parameter (0x8000)
    SDOEntry testParam;
    testParam.index = 0x8000;
    testParam.subIndex = 0;
    testParam.name = "Test Parameter";
    testParam.dataType = SDODataType::UNSIGNED32;
    testParam.objectType = SDOObjectType::VAR;
    testParam.access = SDOAccess::READ_WRITE;
    testParam.dataSize = 4;
    testParam.value = "0";
    testParam.isValid = true;
    entries.append(testParam);

    model->setEntries(entries);
    treeView->expandAll();

    statusLabel->setText(QString("Loaded %1 objects (dummy data)").arg(entries.size()));
}

void SDOBrowser::updateDetailsPanel(const SDOEntry& entry)
{
    indexLabel->setText(entry.getIdentifier());
    nameLabel->setText(entry.name);
    typeLabel->setText(QString("%1 (%2)").arg(entry.getDataTypeString()).arg(entry.getObjectTypeString()));
    accessLabel->setText(entry.getAccessString());
    sizeLabel->setText(QString("%1 bytes").arg(entry.dataSize));
    valueEdit->setText(entry.value);

    // Enable/disable controls based on access rights
    readButton->setEnabled(entry.isReadable() && entry.isValid);
    writeButton->setEnabled(entry.isWritable() && entry.isValid);
    valueEdit->setEnabled(entry.isWritable() && entry.isValid);
}

void SDOBrowser::onSelectionChanged()
{
    QModelIndexList selected = treeView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        readButton->setEnabled(false);
        writeButton->setEnabled(false);
        valueEdit->setEnabled(false);
        return;
    }

    SDOEntry entry = model->getEntry(selected.first());
    updateDetailsPanel(entry);
}

void SDOBrowser::onEntryModified(const SDOEntry& entry)
{
    // Entry was edited in the tree view
    statusLabel->setText(QString("Modified: %1").arg(entry.getIdentifier()));

    // Auto-update details panel
    updateDetailsPanel(entry);
}

void SDOBrowser::onReadClicked()
{
    readSelectedEntry();
}

void SDOBrowser::onWriteClicked()
{
    QModelIndexList selected = treeView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        return;
    }

    SDOEntry entry = model->getEntry(selected.first());

    // Update value from edit field
    entry.value = valueEdit->text();
    if (!entry.setValueFromString(entry.value)) {
        QMessageBox::warning(this, "Invalid Value",
            QString("Could not convert '%1' to %2").arg(entry.value).arg(entry.getDataTypeString()));
        return;
    }

    performSDOWrite(entry);
}

void SDOBrowser::onRefreshClicked()
{
    refresh();
}

void SDOBrowser::onFilterTextChanged(const QString& text)
{
    // TODO: Implement filtering
    Q_UNUSED(text);
}

void SDOBrowser::refresh()
{
    statusLabel->setText("Refreshing object dictionary...");
    loadObjectDictionary();
}

void SDOBrowser::readSelectedEntry()
{
    QModelIndexList selected = treeView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        return;
    }

    SDOEntry entry = model->getEntry(selected.first());
    performSDORead(entry.index, entry.subIndex);
}

void SDOBrowser::writeSelectedEntry()
{
    onWriteClicked();
}

void SDOBrowser::readAll()
{
    statusLabel->setText("Reading all objects...");

    // TODO: Implement reading all objects
    QMessageBox::information(this, "Read All",
        "Reading all SDO entries... (not yet implemented with real hardware)");
}

void SDOBrowser::performSDORead(uint16_t index, uint8_t subIndex)
{
    if (!ethercatMaster || !ethercatMaster->isInitialized()) {
        statusLabel->setText("Error: EtherCAT not initialized");
        QMessageBox::warning(this, "Read Failed", "EtherCAT master not initialized");
        return;
    }

    statusLabel->setText(QString("Reading 0x%1:%2...")
        .arg(index, 4, 16, QChar('0'))
        .arg(subIndex, 2, 16, QChar('0')));

    // TODO: Implement actual SDO read using SOEM
    // For now, simulate with dummy data

    QByteArray dummyData;
    QString dummyValue;

    switch (index) {
    case 0x1000: // Device type
        dummyData.resize(4);
        *(uint32_t*)dummyData.data() = 0x00020192;
        dummyValue = QString::number(*(uint32_t*)dummyData.data());
        break;

    case 0x1008: // Device name
        dummyData = "EtherCAT Slave";
        dummyValue = QString::fromLatin1(dummyData);
        break;

    case 0x1009: // Hardware version
        dummyData = "1.0";
        dummyValue = QString::fromLatin1(dummyData);
        break;

    case 0x100A: // Software version
        dummyData = "2.0";
        dummyValue = QString::fromLatin1(dummyData);
        break;

    default:
        dummyData.resize(4);
        *(uint32_t*)dummyData.data() = 0;
        dummyValue = "0";
        break;
    }

    // Update the entry in the model
    QModelIndex idx = model->findEntry(index, subIndex);
    if (idx.isValid()) {
        SDOEntry entry = model->getEntry(idx);
        entry.data = dummyData;
        entry.value = dummyValue;
        entry.parseValue();
        model->updateEntry(entry);

        statusLabel->setText(QString("Read successful: %1 = %2").arg(entry.getIdentifier()).arg(entry.value));
        valueEdit->setText(entry.value);

        emit sdoRead(slavePosition, index, subIndex, dummyData);
    }
}

void SDOBrowser::performSDOWrite(const SDOEntry& entry)
{
    if (!ethercatMaster || !ethercatMaster->isInitialized()) {
        statusLabel->setText("Error: EtherCAT not initialized");
        QMessageBox::warning(this, "Write Failed", "EtherCAT master not initialized");
        return;
    }

    statusLabel->setText(QString("Writing %1 = %2...")
        .arg(entry.getIdentifier())
        .arg(entry.value));

    // TODO: Implement actual SDO write using SOEM
    // For now, just update the model

    model->updateEntry(entry);

    statusLabel->setText(QString("Write successful: %1 = %2").arg(entry.getIdentifier()).arg(entry.value));

    QMessageBox::information(this, "Write Complete",
        QString("Written %1 = %2\n\n(Dummy mode - not written to hardware)")
        .arg(entry.getIdentifier())
        .arg(entry.value));

    emit sdoWritten(slavePosition, entry.index, entry.subIndex, entry.data);
}
