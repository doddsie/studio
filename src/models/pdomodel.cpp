#include "pdomodel.h"
#include <QBrush>
#include <QFont>

PDOModel::PDOModel(QObject *parent)
    : QAbstractTableModel(parent)
    , filterByDirection(false)
    , filterDirection(PDODirection::INPUT)
    , filterBySlave(false)
    , filterSlavePosition(0)
{
}

PDOModel::~PDOModel()
{
}

int PDOModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return filterByDirection || filterBySlave ? filteredEntries.size() : pdoEntries.size();
}

int PDOModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return COL_COUNT;
}

QVariant PDOModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return QVariant();
    }

    const QVector<PDOEntry>& entries = (filterByDirection || filterBySlave) ? filteredEntries : pdoEntries;

    if (index.row() >= entries.size()) {
        return QVariant();
    }

    const PDOEntry& entry = entries[index.row()];

    // Display role
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
            case COL_SLAVE:
                return entry.slavePosition;

            case COL_DIRECTION:
                return entry.getDirectionString();

            case COL_INDEX:
                return entry.getIdentifier();

            case COL_NAME:
                return entry.name.isEmpty() ? "Unnamed" : entry.name;

            case COL_TYPE:
                return pdoDataTypeToString(entry.dataType);

            case COL_VALUE_DEC:
                return entry.getValueDecimal();

            case COL_VALUE_HEX:
                return entry.getValueHex();

            case COL_VALUE_BIN:
                return entry.getValueBinary();

            default:
                return QVariant();
        }
    }

    // Background color for direction
    if (role == Qt::BackgroundRole && index.column() == COL_DIRECTION) {
        if (entry.direction == PDODirection::INPUT) {
            return QBrush(QColor(200, 230, 255));  // Light blue for inputs
        } else {
            return QBrush(QColor(255, 230, 200));  // Light orange for outputs
        }
    }

    // Font - monospace for hex and binary
    if (role == Qt::FontRole && (index.column() == COL_VALUE_HEX || index.column() == COL_VALUE_BIN)) {
        QFont font("Courier");
        return font;
    }

    // Tooltip
    if (role == Qt::ToolTipRole) {
        QString tooltip;
        tooltip += QString("<b>%1</b><br>").arg(entry.name);
        tooltip += QString("Slave: %1<br>").arg(entry.slavePosition);
        tooltip += QString("Direction: %1<br>").arg(entry.getDirectionString());
        tooltip += QString("Index: %1<br>").arg(entry.getIdentifier());
        tooltip += QString("Type: %1<br>").arg(pdoDataTypeToString(entry.dataType));
        tooltip += QString("Bit Length: %1<br>").arg(entry.bitLength);
        tooltip += QString("Offset: %1 bytes + %2 bits<br>").arg(entry.byteOffset).arg(entry.bitOffset);
        tooltip += QString("<hr>");
        tooltip += QString("Decimal: %1<br>").arg(entry.getValueDecimal());
        tooltip += QString("Hex: %1<br>").arg(entry.getValueHex());
        tooltip += QString("Binary: %1").arg(entry.getValueBinary());
        return tooltip;
    }

    // Text alignment
    if (role == Qt::TextAlignmentRole) {
        if (index.column() == COL_SLAVE || index.column() == COL_INDEX) {
            return Qt::AlignCenter;
        }
    }

    return QVariant();
}

QVariant PDOModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
        case COL_SLAVE:      return "Slave";
        case COL_DIRECTION:  return "Dir";
        case COL_INDEX:      return "Index";
        case COL_NAME:       return "Name";
        case COL_TYPE:       return "Type";
        case COL_VALUE_DEC:  return "Value";
        case COL_VALUE_HEX:  return "Hex";
        case COL_VALUE_BIN:  return "Binary";
        default:             return QVariant();
    }
}

Qt::ItemFlags PDOModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    Qt::ItemFlags flags = QAbstractTableModel::flags(index);

    // Make output PDO values editable (decimal column only)
    if (index.column() == COL_VALUE_DEC) {
        const QVector<PDOEntry>& entries = (filterByDirection || filterBySlave) ? filteredEntries : pdoEntries;
        if (index.row() < entries.size()) {
            const PDOEntry& entry = entries[index.row()];
            if (entry.direction == PDODirection::OUTPUT && entry.isValid) {
                flags |= Qt::ItemIsEditable;
            }
        }
    }

    return flags;
}

bool PDOModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || role != Qt::EditRole || index.column() != COL_VALUE_DEC) {
        return false;
    }

    QVector<PDOEntry>& entries = (filterByDirection || filterBySlave) ? filteredEntries : pdoEntries;

    if (index.row() >= entries.size()) {
        return false;
    }

    PDOEntry& entry = entries[index.row()];

    // Only allow editing output PDOs
    if (entry.direction != PDODirection::OUTPUT || !entry.isValid) {
        return false;
    }

    // Try to set the value
    QString valueStr = value.toString();
    if (entry.setValueFromDecimal(valueStr)) {
        // Update the corresponding entry in the main list if using filtered list
        if (filterByDirection || filterBySlave) {
            for (int i = 0; i < pdoEntries.size(); i++) {
                if (pdoEntries[i].index == entry.index &&
                    pdoEntries[i].subIndex == entry.subIndex &&
                    pdoEntries[i].slavePosition == entry.slavePosition) {
                    pdoEntries[i] = entry;
                    break;
                }
            }
        }

        emit dataChanged(index, index, {Qt::DisplayRole});
        emit pdoValueChanged(index.row(), entry);
        return true;
    }

    return false;
}

void PDOModel::setPDOEntries(const QVector<PDOEntry>& entries)
{
    beginResetModel();
    pdoEntries = entries;

    // Apply filters
    if (filterByDirection || filterBySlave) {
        filteredEntries.clear();
        for (const PDOEntry& entry : pdoEntries) {
            if (matchesFilter(entry)) {
                filteredEntries.append(entry);
            }
        }
    }

    endResetModel();
}

void PDOModel::updatePDOEntry(int row, const PDOEntry& entry)
{
    QVector<PDOEntry>& entries = (filterByDirection || filterBySlave) ? filteredEntries : pdoEntries;

    if (row >= 0 && row < entries.size()) {
        entries[row] = entry;

        QModelIndex topLeft = index(row, 0);
        QModelIndex bottomRight = index(row, COL_COUNT - 1);
        emit dataChanged(topLeft, bottomRight);
    }
}

void PDOModel::updatePDOValue(int row, const QByteArray& rawData)
{
    QVector<PDOEntry>& entries = (filterByDirection || filterBySlave) ? filteredEntries : pdoEntries;

    if (row >= 0 && row < entries.size()) {
        entries[row].rawData = rawData;

        // Update value columns
        QModelIndex decIdx = index(row, COL_VALUE_DEC);
        QModelIndex hexIdx = index(row, COL_VALUE_HEX);
        QModelIndex binIdx = index(row, COL_VALUE_BIN);

        emit dataChanged(decIdx, binIdx);
    }
}

void PDOModel::clear()
{
    beginResetModel();
    pdoEntries.clear();
    filteredEntries.clear();
    endResetModel();
}

PDOEntry PDOModel::getPDOEntryAt(int row) const
{
    const QVector<PDOEntry>& entries = (filterByDirection || filterBySlave) ? filteredEntries : pdoEntries;

    if (row >= 0 && row < entries.size()) {
        return entries[row];
    }
    return PDOEntry();
}

void PDOModel::setFilterDirection(PDODirection direction)
{
    filterByDirection = true;
    filterDirection = direction;

    beginResetModel();
    filteredEntries.clear();
    for (const PDOEntry& entry : pdoEntries) {
        if (matchesFilter(entry)) {
            filteredEntries.append(entry);
        }
    }
    endResetModel();
}

void PDOModel::setFilterSlave(int slavePosition)
{
    filterBySlave = true;
    filterSlavePosition = slavePosition;

    beginResetModel();
    filteredEntries.clear();
    for (const PDOEntry& entry : pdoEntries) {
        if (matchesFilter(entry)) {
            filteredEntries.append(entry);
        }
    }
    endResetModel();
}

void PDOModel::clearFilters()
{
    filterByDirection = false;
    filterBySlave = false;

    beginResetModel();
    filteredEntries.clear();
    endResetModel();
}

bool PDOModel::matchesFilter(const PDOEntry& entry) const
{
    if (filterByDirection && entry.direction != filterDirection) {
        return false;
    }

    if (filterBySlave && entry.slavePosition != filterSlavePosition) {
        return false;
    }

    return true;
}
