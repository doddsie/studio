#ifndef PDOMODEL_H
#define PDOMODEL_H

#include <QAbstractTableModel>
#include <QVector>
#include "ethercat/pdoentry.h"

/**
 * @brief Table model for displaying PDO entries
 *
 * Provides a Qt model for displaying PDO data in a QTableView with
 * columns for index, name, type, value (decimal), hex, and binary.
 */
class PDOModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    // Column indices
    enum Column {
        COL_SLAVE = 0,
        COL_DIRECTION,
        COL_INDEX,
        COL_NAME,
        COL_TYPE,
        COL_VALUE_DEC,
        COL_VALUE_HEX,
        COL_VALUE_BIN,
        COL_COUNT  // Number of columns
    };

    explicit PDOModel(QObject *parent = nullptr);
    ~PDOModel();

    // QAbstractTableModel interface
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;

    // Data management
    void setPDOEntries(const QVector<PDOEntry>& entries);
    void updatePDOEntry(int row, const PDOEntry& entry);
    void updatePDOValue(int row, const QByteArray& rawData);
    void clear();

    // Accessors
    PDOEntry getPDOEntryAt(int row) const;
    int getEntryCount() const { return pdoEntries.size(); }

    // Filtering
    void setFilterDirection(PDODirection direction);
    void setFilterSlave(int slavePosition);
    void clearFilters();

signals:
    void pdoValueChanged(int row, const PDOEntry& entry);

private:
    bool matchesFilter(const PDOEntry& entry) const;

    QVector<PDOEntry> pdoEntries;
    QVector<PDOEntry> filteredEntries;

    // Filters
    bool filterByDirection;
    PDODirection filterDirection;
    bool filterBySlave;
    int filterSlavePosition;
};

#endif // PDOMODEL_H
