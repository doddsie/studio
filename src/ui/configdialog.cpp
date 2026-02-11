#include "configdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QFileDialog>
#include <QInputDialog>
#include <QSplitter>

ConfigDialog::ConfigDialog(ConfigManager* manager, QWidget* parent)
    : QDialog(parent)
    , configManager(manager)
{
    setupUI();
    setupConnections();
    refreshConfigList();
}

ConfigDialog::~ConfigDialog()
{
}

void ConfigDialog::setupUI()
{
    setWindowTitle("Configuration Manager");
    resize(800, 600);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Splitter for list and details
    QSplitter* splitter = new QSplitter(Qt::Horizontal);

    // Left side - configuration list
    QWidget* leftWidget = new QWidget();
    QVBoxLayout* leftLayout = new QVBoxLayout(leftWidget);

    QLabel* listLabel = new QLabel("Available Configurations:");
    leftLayout->addWidget(listLabel);

    configListWidget = new QListWidget();
    leftLayout->addWidget(configListWidget);

    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();

    newButton = new QPushButton("New...");
    buttonLayout->addWidget(newButton);

    loadButton = new QPushButton("Load");
    loadButton->setEnabled(false);
    buttonLayout->addWidget(loadButton);

    deleteButton = new QPushButton("Delete");
    deleteButton->setEnabled(false);
    buttonLayout->addWidget(deleteButton);

    leftLayout->addLayout(buttonLayout);

    splitter->addWidget(leftWidget);

    // Right side - details panel
    QWidget* rightWidget = new QWidget();
    QVBoxLayout* rightLayout = new QVBoxLayout(rightWidget);

    QGroupBox* detailsGroup = new QGroupBox("Configuration Details");
    QFormLayout* detailsLayout = new QFormLayout(detailsGroup);

    nameLabel = new QLabel("-");
    detailsLayout->addRow("Name:", nameLabel);

    adapterLabel = new QLabel("-");
    detailsLayout->addRow("Adapter:", adapterLabel);

    slaveCountLabel = new QLabel("-");
    detailsLayout->addRow("Slaves:", slaveCountLabel);

    createdLabel = new QLabel("-");
    detailsLayout->addRow("Created:", createdLabel);

    modifiedLabel = new QLabel("-");
    detailsLayout->addRow("Modified:", modifiedLabel);

    descriptionEdit = new QTextEdit();
    descriptionEdit->setReadOnly(true);
    descriptionEdit->setMaximumHeight(100);
    detailsLayout->addRow("Description:", descriptionEdit);

    rightLayout->addWidget(detailsGroup);

    // Export/Import buttons
    QHBoxLayout* ioLayout = new QHBoxLayout();

    exportButton = new QPushButton("Export JSON...");
    exportButton->setEnabled(false);
    ioLayout->addWidget(exportButton);

    importButton = new QPushButton("Import JSON...");
    ioLayout->addWidget(importButton);

    ioLayout->addStretch();

    rightLayout->addLayout(ioLayout);
    rightLayout->addStretch();

    splitter->addWidget(rightWidget);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);

    // Close button
    QHBoxLayout* closeLayout = new QHBoxLayout();
    closeLayout->addStretch();

    closeButton = new QPushButton("Close");
    closeLayout->addWidget(closeButton);

    mainLayout->addLayout(closeLayout);
}

void ConfigDialog::setupConnections()
{
    connect(configListWidget, &QListWidget::itemSelectionChanged,
            this, &ConfigDialog::onConfigListItemChanged);
    connect(configListWidget, &QListWidget::itemDoubleClicked,
            this, &ConfigDialog::onLoadClicked);

    connect(newButton, &QPushButton::clicked, this, &ConfigDialog::onNewClicked);
    connect(loadButton, &QPushButton::clicked, this, &ConfigDialog::onLoadClicked);
    connect(deleteButton, &QPushButton::clicked, this, &ConfigDialog::onDeleteClicked);
    connect(exportButton, &QPushButton::clicked, this, &ConfigDialog::onExportClicked);
    connect(importButton, &QPushButton::clicked, this, &ConfigDialog::onImportClicked);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
}

void ConfigDialog::setCurrentNetworkState(const QVector<SlaveInfo>& slaves, const QString& adapter)
{
    currentSlaves = slaves;
    currentAdapter = adapter;
}

void ConfigDialog::refreshConfigList()
{
    configListWidget->clear();

    QString configDir = ConfigManager::getDefaultConfigDirectory();
    QStringList configs = configManager->getAvailableConfigurations(configDir);

    for (const QString& configFile : configs) {
        QString fullPath = configDir + "/" + configFile;
        QListWidgetItem* item = new QListWidgetItem(configFile);
        item->setData(Qt::UserRole, fullPath);
        configListWidget->addItem(item);
    }
}

void ConfigDialog::loadSelected()
{
    QListWidgetItem* item = configListWidget->currentItem();
    if (!item) {
        return;
    }

    QString filePath = item->data(Qt::UserRole).toString();
    NetworkConfiguration config = configManager->loadConfiguration(filePath);

    if (!config.isValid()) {
        QMessageBox::warning(this, "Load Failed",
            QString("Could not load configuration:\n%1").arg(configManager->getLastError()));
        return;
    }

    selectedConfig = config;
    emit configurationSelected(config);

    QMessageBox::information(this, "Configuration Loaded",
        QString("Configuration '%1' loaded successfully.\n\n"
                "Adapter: %2\n"
                "Slaves: %3")
        .arg(config.name)
        .arg(config.adapter)
        .arg(config.slaves.size()));
}

void ConfigDialog::saveNew()
{
    if (currentSlaves.isEmpty()) {
        QMessageBox::information(this, "No Configuration",
            "Please scan the network first to create a configuration.");
        return;
    }

    bool ok;
    QString name = QInputDialog::getText(this, "New Configuration",
                                         "Configuration name:",
                                         QLineEdit::Normal,
                                         "My Configuration", &ok);
    if (!ok || name.isEmpty()) {
        return;
    }

    QString description = QInputDialog::getText(this, "Configuration Description",
                                                "Description (optional):",
                                                QLineEdit::Normal,
                                                "", &ok);

    NetworkConfiguration config = ConfigManager::createFromSlaves(currentSlaves, currentAdapter, name);
    if (!description.isEmpty()) {
        config.description = description;
    }

    QString fileName = name.replace(" ", "_") + ".json";
    QString filePath = ConfigManager::getDefaultConfigDirectory() + "/" + fileName;

    if (configManager->saveConfiguration(config, filePath)) {
        QMessageBox::information(this, "Configuration Saved",
            QString("Configuration saved successfully:\n%1").arg(filePath));
        refreshConfigList();
    } else {
        QMessageBox::warning(this, "Save Failed",
            QString("Could not save configuration:\n%1").arg(configManager->getLastError()));
    }
}

void ConfigDialog::deleteSelected()
{
    QListWidgetItem* item = configListWidget->currentItem();
    if (!item) {
        return;
    }

    QString filePath = item->data(Qt::UserRole).toString();

    QMessageBox::StandardButton reply = QMessageBox::question(this,
        "Delete Configuration",
        QString("Are you sure you want to delete this configuration?\n\n%1")
        .arg(item->text()),
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        QFile file(filePath);
        if (file.remove()) {
            QMessageBox::information(this, "Deleted", "Configuration deleted successfully.");
            refreshConfigList();
            clearDetails();
        } else {
            QMessageBox::warning(this, "Delete Failed", "Could not delete configuration file.");
        }
    }
}

void ConfigDialog::onConfigListItemChanged()
{
    QListWidgetItem* item = configListWidget->currentItem();
    bool hasSelection = (item != nullptr);

    loadButton->setEnabled(hasSelection);
    deleteButton->setEnabled(hasSelection);
    exportButton->setEnabled(hasSelection);

    if (hasSelection) {
        QString filePath = item->data(Qt::UserRole).toString();
        NetworkConfiguration config = configManager->loadConfiguration(filePath);
        updateConfigDetails(config);
    } else {
        clearDetails();
    }
}

void ConfigDialog::onLoadClicked()
{
    loadSelected();
}

void ConfigDialog::onSaveClicked()
{
    saveNew();
}

void ConfigDialog::onDeleteClicked()
{
    deleteSelected();
}

void ConfigDialog::onNewClicked()
{
    saveNew();
}

void ConfigDialog::onExportClicked()
{
    QListWidgetItem* item = configListWidget->currentItem();
    if (!item) {
        return;
    }

    QString filePath = item->data(Qt::UserRole).toString();
    NetworkConfiguration config = configManager->loadConfiguration(filePath);

    if (!config.isValid()) {
        QMessageBox::warning(this, "Export Failed", "Could not load configuration.");
        return;
    }

    QString exportPath = QFileDialog::getSaveFileName(this,
        "Export Configuration",
        config.name + ".json",
        "JSON Files (*.json)");

    if (exportPath.isEmpty()) {
        return;
    }

    if (configManager->saveConfiguration(config, exportPath)) {
        QMessageBox::information(this, "Exported", "Configuration exported successfully.");
    } else {
        QMessageBox::warning(this, "Export Failed", configManager->getLastError());
    }
}

void ConfigDialog::onImportClicked()
{
    QString importPath = QFileDialog::getOpenFileName(this,
        "Import Configuration",
        "",
        "JSON Files (*.json)");

    if (importPath.isEmpty()) {
        return;
    }

    NetworkConfiguration config = configManager->loadConfiguration(importPath);

    if (!config.isValid()) {
        QMessageBox::warning(this, "Import Failed", configManager->getLastError());
        return;
    }

    // Save to default location
    QString fileName = config.name.replace(" ", "_") + ".json";
    QString savePath = ConfigManager::getDefaultConfigDirectory() + "/" + fileName;

    if (configManager->saveConfiguration(config, savePath)) {
        QMessageBox::information(this, "Imported", "Configuration imported successfully.");
        refreshConfigList();
    } else {
        QMessageBox::warning(this, "Import Failed", configManager->getLastError());
    }
}

void ConfigDialog::updateConfigDetails(const NetworkConfiguration& config)
{
    if (!config.isValid()) {
        clearDetails();
        return;
    }

    nameLabel->setText(config.name);
    adapterLabel->setText(config.adapter);
    slaveCountLabel->setText(QString::number(config.slaves.size()));
    createdLabel->setText(config.created.toString("yyyy-MM-dd HH:mm:ss"));
    modifiedLabel->setText(config.modified.toString("yyyy-MM-dd HH:mm:ss"));
    descriptionEdit->setPlainText(config.description);
}

void ConfigDialog::clearDetails()
{
    nameLabel->setText("-");
    adapterLabel->setText("-");
    slaveCountLabel->setText("-");
    createdLabel->setText("-");
    modifiedLabel->setText("-");
    descriptionEdit->clear();
}
