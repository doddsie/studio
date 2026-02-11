#include "adapterselectdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QGroupBox>

AdapterSelectDialog::AdapterSelectDialog(QWidget *parent)
    : QDialog(parent)
    , adapterList(nullptr)
    , okButton(nullptr)
    , cancelButton(nullptr)
    , refreshButton(nullptr)
    , infoLabel(nullptr)
    , selectedIndex(-1)
{
    setupUI();
    loadAdapters();
}

AdapterSelectDialog::~AdapterSelectDialog()
{
}

QString AdapterSelectDialog::getSelectedAdapter() const
{
    if (selectedIndex >= 0 && selectedIndex < adapters.size()) {
        return adapters[selectedIndex].name;
    }
    return QString();
}

QString AdapterSelectDialog::getSelectedAdapterDescription() const
{
    if (selectedIndex >= 0 && selectedIndex < adapters.size()) {
        return adapters[selectedIndex].fullName;
    }
    return QString();
}

void AdapterSelectDialog::setupUI()
{
    setWindowTitle("Select Network Adapter");
    setModal(true);
    resize(600, 400);

    // Main layout
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Info label
    infoLabel = new QLabel(
        "Select the network adapter connected to your EtherCAT network.\n"
        "Note: On Linux/macOS, root privileges may be required.");
    infoLabel->setWordWrap(true);
    mainLayout->addWidget(infoLabel);

    // Adapter list group
    QGroupBox* listGroup = new QGroupBox("Available Network Adapters");
    QVBoxLayout* listLayout = new QVBoxLayout(listGroup);

    adapterList = new QListWidget();
    adapterList->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(adapterList, &QListWidget::currentRowChanged,
            this, &AdapterSelectDialog::onAdapterSelected);
    connect(adapterList, &QListWidget::itemDoubleClicked,
            this, &QDialog::accept);

    listLayout->addWidget(adapterList);
    mainLayout->addWidget(listGroup);

    // Button layout
    QHBoxLayout* buttonLayout = new QHBoxLayout();

    refreshButton = new QPushButton("Refresh");
    connect(refreshButton, &QPushButton::clicked, this, &AdapterSelectDialog::onRefresh);
    buttonLayout->addWidget(refreshButton);

    buttonLayout->addStretch();

    okButton = new QPushButton("OK");
    okButton->setDefault(true);
    okButton->setEnabled(false);
    connect(okButton, &QPushButton::clicked, this, &QDialog::accept);
    buttonLayout->addWidget(okButton);

    cancelButton = new QPushButton("Cancel");
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    buttonLayout->addWidget(cancelButton);

    mainLayout->addLayout(buttonLayout);
}

void AdapterSelectDialog::loadAdapters()
{
    adapterList->clear();
    adapters.clear();
    selectedIndex = -1;
    okButton->setEnabled(false);

    // Get available adapters
    adapters = NetworkScanner::getAvailableAdapters();

    if (adapters.isEmpty()) {
        QListWidgetItem* item = new QListWidgetItem("No network adapters found");
        item->setFlags(Qt::NoItemFlags);
        adapterList->addItem(item);

#ifndef SOEM_AVAILABLE
        QListWidgetItem* soemItem = new QListWidgetItem(
            "SOEM library not available - build with SOEM support to use EtherCAT features");
        soemItem->setFlags(Qt::NoItemFlags);
        adapterList->addItem(soemItem);
#endif

        return;
    }

    // Populate list with adapters
    for (const NetworkAdapter& adapter : adapters) {
        QListWidgetItem* item = new QListWidgetItem(adapter.fullName);
        item->setToolTip(QString("Name: %1\nDescription: %2")
            .arg(adapter.name)
            .arg(adapter.description));
        adapterList->addItem(item);
    }

    // Select first adapter by default
    if (!adapters.isEmpty()) {
        adapterList->setCurrentRow(0);
    }
}

void AdapterSelectDialog::onAdapterSelected(int index)
{
    selectedIndex = index;
    okButton->setEnabled(index >= 0 && index < adapters.size());
}

void AdapterSelectDialog::onRefresh()
{
    loadAdapters();
}
