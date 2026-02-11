#ifndef SLAVELISTWIDGET_H
#define SLAVELISTWIDGET_H

#include <QWidget>
#include <QTableView>
#include <QVBoxLayout>
#include <QMenu>
#include "models/slavelistmodel.h"
#include "ethercat/slaveinfo.h"

/**
 * @brief Widget for displaying and interacting with EtherCAT slave list
 *
 * Provides a table view of all slaves on the network with:
 * - Color-coded state indicators
 * - Selection support
 * - Context menu for operations
 * - Auto-refresh capability
 */
class SlaveListWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SlaveListWidget(QWidget *parent = nullptr);
    ~SlaveListWidget();

    // Data management
    void setSlaves(const QVector<SlaveInfo>& slaves);
    void updateSlave(int position, const SlaveInfo& info);
    void clear();

    // Selection
    SlaveInfo getSelectedSlave() const;
    int getSelectedSlavePosition() const;
    bool hasSelection() const;

    // Table configuration
    void setAutoResizeColumns(bool enable);

signals:
    /**
     * @brief Emitted when a slave is selected
     * @param position Slave position (1-based)
     * @param info Slave information
     */
    void slaveSelected(int position, const SlaveInfo& info);

    /**
     * @brief Emitted when a slave is double-clicked
     * @param position Slave position (1-based)
     * @param info Slave information
     */
    void slaveDoubleClicked(int position, const SlaveInfo& info);

    /**
     * @brief Emitted when user requests to view slave details
     * @param position Slave position (1-based)
     */
    void viewDetailsRequested(int position);

    /**
     * @brief Emitted when user requests to reset a slave
     * @param position Slave position (1-based)
     */
    void resetSlaveRequested(int position);

private slots:
    void onSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected);
    void onDoubleClicked(const QModelIndex& index);
    void onCustomContextMenu(const QPoint& pos);
    void onViewDetails();
    void onResetSlave();
    void onRefresh();

private:
    void setupUI();
    void setupContextMenu();
    void configureTable();

    QTableView* tableView;
    SlaveListModel* model;
    QMenu* contextMenu;

    QAction* viewDetailsAction;
    QAction* resetSlaveAction;
    QAction* refreshAction;
};

#endif // SLAVELISTWIDGET_H
