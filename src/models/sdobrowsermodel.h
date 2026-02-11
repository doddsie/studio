#ifndef SDOBROWSERMODEL_H
#define SDOBROWSERMODEL_H

#include <QAbstractItemModel>
#include <QVector>
#include <QMap>
#include "ethercat/sdoentry.h"

/**
 * @brief Tree item for SDO Browser
 */
class SDOTreeItem
{
public:
    explicit SDOTreeItem(const SDOEntry& entry, SDOTreeItem* parent = nullptr);
    ~SDOTreeItem();

    void appendChild(SDOTreeItem* child);
    SDOTreeItem* child(int row);
    int childCount() const;
    int row() const;
    SDOTreeItem* parentItem();

    SDOEntry entry;

private:
    QVector<SDOTreeItem*> children;
    SDOTreeItem* parent;
};

/**
 * @brief SDO Browser Model - tree model for object dictionary
 *
 * Displays object dictionary as hierarchical tree:
 * - Root items are main objects (index)
 * - Child items are sub-indices
 */
class SDOBrowserModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    enum Columns {
        COL_INDEX = 0,
        COL_NAME,
        COL_TYPE,
        COL_VALUE,
        COL_ACCESS,
        COL_COUNT
    };

    explicit SDOBrowserModel(QObject* parent = nullptr);
    ~SDOBrowserModel();

    // QAbstractItemModel interface
    QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex& index) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    // Data management
    void setEntries(const QVector<SDOEntry>& entries);
    void clear();
    void updateEntry(const SDOEntry& entry);

    // Query
    SDOEntry getEntry(const QModelIndex& index) const;
    QModelIndex findEntry(uint16_t index, uint8_t subIndex) const;

signals:
    void entryModified(const SDOEntry& entry);

private:
    void setupModelData();
    SDOTreeItem* getItem(const QModelIndex& index) const;

    SDOTreeItem* rootItem;
    QVector<SDOEntry> allEntries;
    QMap<uint32_t, int> entryMap;  // Key: (index << 16) | subIndex, Value: position in allEntries
};

#endif // SDOBROWSERMODEL_H
