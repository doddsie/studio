#include "slavelistmodel.h"
#include <QBrush>
#include <QFont>

SlaveListModel::SlaveListModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

SlaveListModel::~SlaveListModel()
{
}

int SlaveListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return slaves.size();
}

int SlaveListModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return COL_COUNT;
}

QVariant SlaveListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= slaves.size()) {
        return QVariant();
    }

    const SlaveInfo& slave = slaves[index.row()];

    // Display role - text to show in cells
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case COL_POSITION:
                return slave.position;

            case COL_NAME:
                return slave.name.isEmpty() ? QString("Slave %1").arg(slave.position) : slave.name;

            case COL_STATE:
                return ethercatStateToString(slave.currentState);

            case COL_VENDOR_ID:
                return QString("0x%1").arg(slave.vendorId, 8, 16, QChar('0')).toUpper();

            case COL_PRODUCT_CODE:
                return QString("0x%1").arg(slave.productCode, 8, 16, QChar('0')).toUpper();

            case COL_REVISION:
                return QString("0x%1").arg(slave.revisionNumber, 8, 16, QChar('0')).toUpper();

            case COL_SERIAL:
                return slave.serialNumber;

            default:
                return QVariant();
        }
    }

    // Background color role - color-code by state
    if (role == Qt::BackgroundRole && index.column() == COL_STATE) {
        return QBrush(getStateColor(slave.currentState));
    }

    // Text color role - ensure text is readable on colored backgrounds
    if (role == Qt::ForegroundRole && index.column() == COL_STATE) {
        // Use white text for darker backgrounds
        if (slave.currentState == EtherCATState::OP ||
            slave.currentState == EtherCATState::ERROR) {
            return QBrush(Qt::white);
        }
    }

    // Font role - bold for operational slaves
    if (role == Qt::FontRole && slave.currentState == EtherCATState::OP) {
        QFont font;
        font.setBold(true);
        return font;
    }

    // Tooltip role - detailed information
    if (role == Qt::ToolTipRole) {
        QString tooltip;
        tooltip += QString("<b>%1</b><br>").arg(slave.getDescription());
        tooltip += QString("<hr>");
        tooltip += QString("Position: %1<br>").arg(slave.position);
        tooltip += QString("State: %1<br>").arg(ethercatStateToString(slave.currentState));
        tooltip += QString("Vendor ID: 0x%1<br>").arg(slave.vendorId, 8, 16, QChar('0'));
        tooltip += QString("Product Code: 0x%1<br>").arg(slave.productCode, 8, 16, QChar('0'));
        tooltip += QString("Revision: 0x%1<br>").arg(slave.revisionNumber, 8, 16, QChar('0'));
        tooltip += QString("Serial: %1<br>").arg(slave.serialNumber);

        if (slave.hasError) {
            tooltip += QString("<br><font color='red'>ERROR: AL Status Code 0x%1</font>")
                .arg(slave.alStatusCode, 4, 16, QChar('0'));
        }

        tooltip += QString("<hr>");
        tooltip += QString("Input: %1 bytes, Output: %2 bytes<br>")
            .arg(slave.inputBytes).arg(slave.outputBytes);

        // Protocol support
        QStringList protocols;
        if (slave.coeSupported) protocols << "CoE";
        if (slave.foeSupported) protocols << "FoE";
        if (slave.eoeSupported) protocols << "EoE";
        if (slave.soeSupported) protocols << "SoE";
        if (!protocols.isEmpty()) {
            tooltip += QString("Protocols: %1<br>").arg(protocols.join(", "));
        }

        if (slave.dcSupported) {
            tooltip += QString("Distributed Clocks: Yes<br>");
        }

        return tooltip;
    }

    // Text alignment - center position and state columns
    if (role == Qt::TextAlignmentRole) {
        if (index.column() == COL_POSITION || index.column() == COL_STATE) {
            return Qt::AlignCenter;
        }
    }

    return QVariant();
}

QVariant SlaveListModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
        case COL_POSITION:      return "Pos";
        case COL_NAME:          return "Name";
        case COL_STATE:         return "State";
        case COL_VENDOR_ID:     return "Vendor ID";
        case COL_PRODUCT_CODE:  return "Product Code";
        case COL_REVISION:      return "Revision";
        case COL_SERIAL:        return "Serial Number";
        default:                return QVariant();
    }
}

void SlaveListModel::setSlaves(const QVector<SlaveInfo>& newSlaves)
{
    beginResetModel();
    slaves = newSlaves;
    endResetModel();
}

void SlaveListModel::updateSlave(int position, const SlaveInfo& info)
{
    // Find the slave by position
    for (int i = 0; i < slaves.size(); i++) {
        if (slaves[i].position == position) {
            slaves[i] = info;

            // Emit dataChanged for this row
            QModelIndex topLeft = index(i, 0);
            QModelIndex bottomRight = index(i, COL_COUNT - 1);
            emit dataChanged(topLeft, bottomRight);
            break;
        }
    }
}

void SlaveListModel::clear()
{
    beginResetModel();
    slaves.clear();
    endResetModel();
}

SlaveInfo SlaveListModel::getSlaveAt(int row) const
{
    if (row >= 0 && row < slaves.size()) {
        return slaves[row];
    }
    return SlaveInfo();
}

QColor SlaveListModel::getStateColor(EtherCATState state)
{
    switch (state) {
        case EtherCATState::NONE:
            return QColor(200, 200, 200);  // Light gray

        case EtherCATState::INIT:
            return QColor(255, 220, 150);  // Light orange

        case EtherCATState::PREOP:
            return QColor(255, 255, 150);  // Light yellow

        case EtherCATState::BOOT:
            return QColor(200, 200, 255);  // Light blue

        case EtherCATState::SAFEOP:
            return QColor(150, 220, 255);  // Sky blue

        case EtherCATState::OP:
            return QColor(100, 200, 100);  // Green

        case EtherCATState::ERROR:
            return QColor(255, 100, 100);  // Red

        default:
            return QColor(220, 220, 220);  // Gray
    }
}

QString SlaveListModel::getStateIcon(EtherCATState state)
{
    // Unicode symbols for states (can be replaced with actual icons)
    switch (state) {
        case EtherCATState::NONE:   return "○";  // Empty circle
        case EtherCATState::INIT:   return "◐";  // Half circle
        case EtherCATState::PREOP:  return "◑";  // Half circle inverse
        case EtherCATState::BOOT:   return "◎";  // Double circle
        case EtherCATState::SAFEOP: return "◉";  // Filled circle with dot
        case EtherCATState::OP:     return "●";  // Filled circle
        case EtherCATState::ERROR:  return "✖";  // X mark
        default:                    return "?";
    }
}
