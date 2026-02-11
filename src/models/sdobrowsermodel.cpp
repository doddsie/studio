#include "sdobrowsermodel.h"
#include <QBrush>
#include <QFont>

// ============================================================================
// SDOTreeItem Implementation
// ============================================================================

SDOTreeItem::SDOTreeItem(const SDOEntry& entry, SDOTreeItem* parent)
    : entry(entry)
    , parent(parent)
{
}

SDOTreeItem::~SDOTreeItem()
{
    qDeleteAll(children);
}

void SDOTreeItem::appendChild(SDOTreeItem* child)
{
    children.append(child);
}

SDOTreeItem* SDOTreeItem::child(int row)
{
    if (row < 0 || row >= children.size()) {
        return nullptr;
    }
    return children.at(row);
}

int SDOTreeItem::childCount() const
{
    return children.size();
}

int SDOTreeItem::row() const
{
    if (parent) {
        return parent->children.indexOf(const_cast<SDOTreeItem*>(this));
    }
    return 0;
}

SDOTreeItem* SDOTreeItem::parentItem()
{
    return parent;
}

// ============================================================================
// SDOBrowserModel Implementation
// ============================================================================

SDOBrowserModel::SDOBrowserModel(QObject* parent)
    : QAbstractItemModel(parent)
    , rootItem(nullptr)
{
    // Create root item
    SDOEntry rootEntry;
    rootEntry.name = "Object Dictionary";
    rootItem = new SDOTreeItem(rootEntry);
}

SDOBrowserModel::~SDOBrowserModel()
{
    delete rootItem;
}

QModelIndex SDOBrowserModel::index(int row, int column, const QModelIndex& parent) const
{
    if (!hasIndex(row, column, parent)) {
        return QModelIndex();
    }

    SDOTreeItem* parentItem = getItem(parent);
    SDOTreeItem* childItem = parentItem->child(row);

    if (childItem) {
        return createIndex(row, column, childItem);
    }
    return QModelIndex();
}

QModelIndex SDOBrowserModel::parent(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return QModelIndex();
    }

    SDOTreeItem* childItem = getItem(index);
    SDOTreeItem* parentItem = childItem->parentItem();

    if (parentItem == rootItem || parentItem == nullptr) {
        return QModelIndex();
    }

    return createIndex(parentItem->row(), 0, parentItem);
}

int SDOBrowserModel::rowCount(const QModelIndex& parent) const
{
    SDOTreeItem* parentItem = getItem(parent);
    return parentItem->childCount();
}

int SDOBrowserModel::columnCount(const QModelIndex& parent) const
{
    Q_UNUSED(parent);
    return COL_COUNT;
}

QVariant SDOBrowserModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) {
        return QVariant();
    }

    SDOTreeItem* item = getItem(index);
    const SDOEntry& entry = item->entry;

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case COL_INDEX:
            return entry.getIdentifier();
        case COL_NAME:
            return entry.name;
        case COL_TYPE:
            return entry.getDataTypeString();
        case COL_VALUE:
            return entry.value;
        case COL_ACCESS:
            return entry.getAccessString();
        default:
            return QVariant();
        }
    }
    else if (role == Qt::ForegroundRole) {
        // Color code by access rights
        if (index.column() == COL_ACCESS) {
            if (entry.access == SDOAccess::READ_ONLY) {
                return QBrush(QColor(0, 100, 200)); // Blue
            } else if (entry.access == SDOAccess::WRITE_ONLY) {
                return QBrush(QColor(200, 100, 0)); // Orange
            } else if (entry.access == SDOAccess::READ_WRITE) {
                return QBrush(QColor(0, 150, 0)); // Green
            }
        }
    }
    else if (role == Qt::FontRole) {
        if (index.column() == COL_INDEX || index.column() == COL_VALUE) {
            QFont font;
            font.setFamily("Monospace");
            return font;
        }
    }
    else if (role == Qt::ToolTipRole) {
        QString tooltip;
        tooltip += QString("Index: %1\n").arg(entry.getIdentifier());
        tooltip += QString("Name: %1\n").arg(entry.name);
        tooltip += QString("Type: %1\n").arg(entry.getDataTypeString());
        tooltip += QString("Object Type: %1\n").arg(entry.getObjectTypeString());
        tooltip += QString("Access: %1\n").arg(entry.getAccessString());
        tooltip += QString("Size: %1 bytes\n").arg(entry.dataSize);
        tooltip += QString("Value: %1").arg(entry.value);
        return tooltip;
    }

    return QVariant();
}

QVariant SDOBrowserModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        switch (section) {
        case COL_INDEX: return "Index";
        case COL_NAME: return "Name";
        case COL_TYPE: return "Type";
        case COL_VALUE: return "Value";
        case COL_ACCESS: return "Access";
        default: return QVariant();
        }
    }
    return QVariant();
}

Qt::ItemFlags SDOBrowserModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    Qt::ItemFlags flags = QAbstractItemModel::flags(index);

    // Value column is editable if entry is writable
    if (index.column() == COL_VALUE) {
        SDOTreeItem* item = getItem(index);
        if (item->entry.isWritable()) {
            flags |= Qt::ItemIsEditable;
        }
    }

    return flags;
}

bool SDOBrowserModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || role != Qt::EditRole || index.column() != COL_VALUE) {
        return false;
    }

    SDOTreeItem* item = getItem(index);
    if (!item->entry.isWritable()) {
        return false;
    }

    // Update the entry value
    QString newValue = value.toString();
    if (item->entry.setValueFromString(newValue)) {
        emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole});
        emit entryModified(item->entry);
        return true;
    }

    return false;
}

void SDOBrowserModel::setEntries(const QVector<SDOEntry>& entries)
{
    beginResetModel();

    // Clear existing tree
    delete rootItem;
    SDOEntry rootEntry;
    rootEntry.name = "Object Dictionary";
    rootItem = new SDOTreeItem(rootEntry);
    allEntries.clear();
    entryMap.clear();

    // Store entries
    allEntries = entries;

    // Build entry map and tree structure
    QMap<uint16_t, SDOTreeItem*> indexItems;

    for (int i = 0; i < allEntries.size(); i++) {
        const SDOEntry& entry = allEntries[i];
        uint32_t key = (static_cast<uint32_t>(entry.index) << 16) | entry.subIndex;
        entryMap[key] = i;

        if (entry.subIndex == 0) {
            // Main object - add as root child
            SDOTreeItem* item = new SDOTreeItem(entry, rootItem);
            rootItem->appendChild(item);
            indexItems[entry.index] = item;
        }
    }

    // Add sub-indices
    for (int i = 0; i < allEntries.size(); i++) {
        const SDOEntry& entry = allEntries[i];

        if (entry.subIndex != 0 && indexItems.contains(entry.index)) {
            // Sub-index - add as child of main object
            SDOTreeItem* parentItem = indexItems[entry.index];
            SDOTreeItem* item = new SDOTreeItem(entry, parentItem);
            parentItem->appendChild(item);
        }
    }

    endResetModel();
}

void SDOBrowserModel::clear()
{
    setEntries(QVector<SDOEntry>());
}

void SDOBrowserModel::updateEntry(const SDOEntry& entry)
{
    uint32_t key = (static_cast<uint32_t>(entry.index) << 16) | entry.subIndex;

    if (entryMap.contains(key)) {
        int pos = entryMap[key];
        allEntries[pos] = entry;

        // Find and update the item in the tree
        QModelIndex idx = findEntry(entry.index, entry.subIndex);
        if (idx.isValid()) {
            SDOTreeItem* item = getItem(idx);
            item->entry = entry;

            // Emit data changed for the entire row
            QModelIndex startIdx = index(idx.row(), 0, idx.parent());
            QModelIndex endIdx = index(idx.row(), COL_COUNT - 1, idx.parent());
            emit dataChanged(startIdx, endIdx);
        }
    }
}

SDOEntry SDOBrowserModel::getEntry(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return SDOEntry();
    }

    SDOTreeItem* item = getItem(index);
    return item->entry;
}

QModelIndex SDOBrowserModel::findEntry(uint16_t index, uint8_t subIndex) const
{
    // Search through tree to find matching entry
    for (int i = 0; i < rootItem->childCount(); i++) {
        SDOTreeItem* mainItem = rootItem->child(i);

        if (mainItem->entry.index == index && mainItem->entry.subIndex == subIndex) {
            return createIndex(i, 0, mainItem);
        }

        // Check children
        for (int j = 0; j < mainItem->childCount(); j++) {
            SDOTreeItem* childItem = mainItem->child(j);

            if (childItem->entry.index == index && childItem->entry.subIndex == subIndex) {
                return createIndex(j, 0, childItem);
            }
        }
    }

    return QModelIndex();
}

SDOTreeItem* SDOBrowserModel::getItem(const QModelIndex& index) const
{
    if (index.isValid()) {
        SDOTreeItem* item = static_cast<SDOTreeItem*>(index.internalPointer());
        if (item) {
            return item;
        }
    }
    return rootItem;
}
