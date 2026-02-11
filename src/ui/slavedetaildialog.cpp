#include "slavedetaildialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QFont>

SlaveDetailDialog::SlaveDetailDialog(const SlaveInfo& slave, QWidget *parent)
    : QDialog(parent)
    , slaveInfo(slave)
{
    setupUI();
}

SlaveDetailDialog::~SlaveDetailDialog()
{
}

void SlaveDetailDialog::setupUI()
{
    setWindowTitle(QString("Slave Details - %1").arg(slaveInfo.getDescription()));
    resize(600, 700);

    // Main layout
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Create scroll area for groups
    QScrollArea* scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    QWidget* scrollWidget = new QWidget();
    QVBoxLayout* scrollLayout = new QVBoxLayout(scrollWidget);

    // Add information groups
    scrollLayout->addWidget(createDeviceInfoGroup());
    scrollLayout->addWidget(createStateInfoGroup());
    scrollLayout->addWidget(createPDOInfoGroup());
    scrollLayout->addWidget(createProtocolInfoGroup());
    scrollLayout->addWidget(createCommunicationInfoGroup());

    scrollLayout->addStretch();

    scrollArea->setWidget(scrollWidget);
    mainLayout->addWidget(scrollArea);

    // Button box
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    QPushButton* closeButton = new QPushButton("Close");
    closeButton->setDefault(true);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    buttonLayout->addWidget(closeButton);

    mainLayout->addLayout(buttonLayout);
}

QGroupBox* SlaveDetailDialog::createDeviceInfoGroup()
{
    QGroupBox* group = new QGroupBox("Device Information");
    QGridLayout* layout = new QGridLayout(group);
    int row = 0;

    addInfoRow(layout, row, "Position:", QString::number(slaveInfo.position));
    addInfoRow(layout, row, "Name:", slaveInfo.name);
    addInfoRow(layout, row, "Manufacturer:", slaveInfo.manufacturer);
    addInfoRow(layout, row, "Vendor ID:", formatHex(slaveInfo.vendorId));
    addInfoRow(layout, row, "Product Code:", formatHex(slaveInfo.productCode));
    addInfoRow(layout, row, "Revision Number:", formatHex(slaveInfo.revisionNumber));
    addInfoRow(layout, row, "Serial Number:", QString::number(slaveInfo.serialNumber));
    addInfoRow(layout, row, "Alias Address:", formatHex(slaveInfo.aliasAddress, 4));
    addInfoRow(layout, row, "Physical Address:", formatHex(slaveInfo.physicalAddress, 4));

    return group;
}

QGroupBox* SlaveDetailDialog::createStateInfoGroup()
{
    QGroupBox* group = new QGroupBox("State Information");
    QGridLayout* layout = new QGridLayout(group);
    int row = 0;

    addInfoRow(layout, row, "Current State:", ethercatStateToString(slaveInfo.currentState));
    addInfoRow(layout, row, "Requested State:", ethercatStateToString(slaveInfo.requestedState));

    if (slaveInfo.hasError) {
        QString errorInfo = QString("YES - AL Status: 0x%1")
            .arg(slaveInfo.alStatusCode, 4, 16, QChar('0'));
        addInfoRow(layout, row, "Has Error:", errorInfo);

        // Get error label at this row to color it red
        QLabel* errorLabel = qobject_cast<QLabel*>(layout->itemAtPosition(row - 1, 1)->widget());
        if (errorLabel) {
            errorLabel->setStyleSheet("color: red; font-weight: bold;");
        }
    } else {
        addInfoRow(layout, row, "Has Error:", "No");
    }

    addInfoRow(layout, row, "Responding:", boolToYesNo(slaveInfo.isResponding));
    addInfoRow(layout, row, "Working Counter:", QString::number(slaveInfo.workingCounter));

    return group;
}

QGroupBox* SlaveDetailDialog::createPDOInfoGroup()
{
    QGroupBox* group = new QGroupBox("Process Data Objects (PDO)");
    QGridLayout* layout = new QGridLayout(group);
    int row = 0;

    addInfoRow(layout, row, "Input Bytes:", QString::number(slaveInfo.inputBytes));
    addInfoRow(layout, row, "Input Bits:", QString::number(slaveInfo.inputBits));
    addInfoRow(layout, row, "Output Bytes:", QString::number(slaveInfo.outputBytes));
    addInfoRow(layout, row, "Output Bits:", QString::number(slaveInfo.outputBits));

    if (slaveInfo.inputBytes > 0 || slaveInfo.outputBytes > 0) {
        addInfoRow(layout, row, "Total I/O:",
            QString("%1 bytes (%2 in, %3 out)")
                .arg(slaveInfo.inputBytes + slaveInfo.outputBytes)
                .arg(slaveInfo.inputBytes)
                .arg(slaveInfo.outputBytes));
    }

    return group;
}

QGroupBox* SlaveDetailDialog::createProtocolInfoGroup()
{
    QGroupBox* group = new QGroupBox("Protocol Support");
    QGridLayout* layout = new QGridLayout(group);
    int row = 0;

    addInfoRow(layout, row, "CoE (CANopen over EtherCAT):", boolToYesNo(slaveInfo.coeSupported));
    if (slaveInfo.coeSupported) {
        addInfoRow(layout, row, "  → SDO Access:", boolToYesNo(slaveInfo.sdoSupported));
        addInfoRow(layout, row, "  → SDO Info:", boolToYesNo(slaveInfo.sdoInfoSupported));
    }

    addInfoRow(layout, row, "FoE (File over EtherCAT):", boolToYesNo(slaveInfo.foeSupported));
    addInfoRow(layout, row, "EoE (Ethernet over EtherCAT):", boolToYesNo(slaveInfo.eoeSupported));
    addInfoRow(layout, row, "SoE (Servo over EtherCAT):", boolToYesNo(slaveInfo.soeSupported));

    return group;
}

QGroupBox* SlaveDetailDialog::createCommunicationInfoGroup()
{
    QGroupBox* group = new QGroupBox("Communication");
    QGridLayout* layout = new QGridLayout(group);
    int row = 0;

    addInfoRow(layout, row, "Distributed Clocks:", boolToYesNo(slaveInfo.dcSupported));
    if (slaveInfo.dcSupported) {
        addInfoRow(layout, row, "  → 64-bit DC:", boolToYesNo(slaveInfo.dc64BitSupported));
    }

    // Add operational status summary
    QString status;
    if (slaveInfo.isOperational()) {
        status = "Operational ✓";
    } else if (slaveInfo.isSafeOperational()) {
        status = "Safe Operational";
    } else {
        status = "Not Operational";
    }
    addInfoRow(layout, row, "Operational Status:", status);

    return group;
}

void SlaveDetailDialog::addInfoRow(QGridLayout* layout, int& row, const QString& label, const QString& value)
{
    QLabel* labelWidget = new QLabel(label);
    QLabel* valueWidget = new QLabel(value);

    // Make label bold
    QFont labelFont = labelWidget->font();
    labelFont.setBold(true);
    labelWidget->setFont(labelFont);

    // Allow value to be selected
    valueWidget->setTextInteractionFlags(Qt::TextSelectableByMouse);

    layout->addWidget(labelWidget, row, 0, Qt::AlignRight | Qt::AlignTop);
    layout->addWidget(valueWidget, row, 1, Qt::AlignLeft | Qt::AlignTop);

    row++;
}

QString SlaveDetailDialog::formatHex(uint32_t value, int width)
{
    return QString("0x%1").arg(value, width, 16, QChar('0')).toUpper();
}

QString SlaveDetailDialog::boolToYesNo(bool value)
{
    return value ? "Yes" : "No";
}
