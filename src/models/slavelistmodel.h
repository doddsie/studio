#ifndef SLAVELISTMODEL_H
#define SLAVELISTMODEL_H

#include <QAbstractTableModel>
#include <QVector>
#include <QColor>
#include "ethercat/slaveinfo.h"

/**
 * @brief Table model for displaying EtherCAT slave list
 *
 * Provides a Qt model for displaying slaves in a QTableView with
 * columns for position, name, state, vendor ID, and product code.
 * Supports color-coded state indicators.
 */
class SlaveListModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    // Column indices
    enum Column {
        COL_POSITION = 0,
        COL_NAME,
        COL_STATE,
        COL_VENDOR_ID,
        COL_PRODUCT_CODE,
        COL_REVISION,
        COL_SERIAL,
        COL_COUNT  // Number of columns
    };

    explicit SlaveListModel(QObject *parent = nullptr);
    ~SlaveListModel();

    // QAbstractTableModel interface
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    // Data management
    void setSlaves(const QVector<SlaveInfo>& slaves);
    void updateSlave(int position, const SlaveInfo& info);
    void clear();

    // Accessors
    SlaveInfo getSlaveAt(int row) const;
    int getSlaveCount() const { return slaves.size(); }

    // Color coding
    static QColor getStateColor(EtherCATState state);
    static QString getStateIcon(EtherCATState state);

private:
    QVector<SlaveInfo> slaves;
};

#endif // SLAVELISTMODEL_H
