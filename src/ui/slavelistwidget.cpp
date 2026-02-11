#include "slavelistwidget.h"
#include <QHeaderView>
#include <QVBoxLayout>
#include <QDebug>

SlaveListWidget::SlaveListWidget(QWidget *parent)
    : QWidget(parent)
    , tableView(nullptr)
    , model(nullptr)
    , contextMenu(nullptr)
    , viewDetailsAction(nullptr)
    , resetSlaveAction(nullptr)
    , refreshAction(nullptr)
{
    setupUI();
    setupContextMenu();
    configureTable();
}

SlaveListWidget::~SlaveListWidget()
{
}

void SlaveListWidget::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    // Create table view
    tableView = new QTableView(this);
    layout->addWidget(tableView);

    // Create model
    model = new SlaveListModel(this);
    tableView->setModel(model);

    // Connect signals
    connect(tableView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &SlaveListWidget::onSelectionChanged);
    connect(tableView, &QTableView::doubleClicked,
            this, &SlaveListWidget::onDoubleClicked);
}

void SlaveListWidget::setupContextMenu()
{
    // Enable context menu
    tableView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tableView, &QTableView::customContextMenuRequested,
            this, &SlaveListWidget::onCustomContextMenu);

    // Create context menu
    contextMenu = new QMenu(this);

    viewDetailsAction = contextMenu->addAction("View Details...");
    connect(viewDetailsAction, &QAction::triggered, this, &SlaveListWidget::onViewDetails);

    contextMenu->addSeparator();

    resetSlaveAction = contextMenu->addAction("Reset Slave");
    connect(resetSlaveAction, &QAction::triggered, this, &SlaveListWidget::onResetSlave);

    contextMenu->addSeparator();

    refreshAction = contextMenu->addAction("Refresh");
    connect(refreshAction, &QAction::triggered, this, &SlaveListWidget::onRefresh);
}

void SlaveListWidget::configureTable()
{
    // Selection behavior
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);

    // Alternating row colors
    tableView->setAlternatingRowColors(true);

    // Grid and styling
    tableView->setShowGrid(true);
    tableView->setGridStyle(Qt::SolidLine);
    tableView->verticalHeader()->setVisible(false);

    // Header
    QHeaderView* header = tableView->horizontalHeader();
    header->setStretchLastSection(true);
    header->setSectionsClickable(true);
    header->setSortIndicatorShown(false);

    // Column widths
    tableView->setColumnWidth(SlaveListModel::COL_POSITION, 50);
    tableView->setColumnWidth(SlaveListModel::COL_NAME, 200);
    tableView->setColumnWidth(SlaveListModel::COL_STATE, 100);
    tableView->setColumnWidth(SlaveListModel::COL_VENDOR_ID, 120);
    tableView->setColumnWidth(SlaveListModel::COL_PRODUCT_CODE, 120);
    tableView->setColumnWidth(SlaveListModel::COL_REVISION, 100);
    tableView->setColumnWidth(SlaveListModel::COL_SERIAL, 120);

    // Row height
    tableView->verticalHeader()->setDefaultSectionSize(24);

    // Tooltips
    tableView->setMouseTracking(true);
}

void SlaveListWidget::setSlaves(const QVector<SlaveInfo>& slaves)
{
    model->setSlaves(slaves);

    // Auto-select first slave if available
    if (slaves.size() > 0) {
        tableView->selectRow(0);
    }
}

void SlaveListWidget::updateSlave(int position, const SlaveInfo& info)
{
    model->updateSlave(position, info);
}

void SlaveListWidget::clear()
{
    model->clear();
}

SlaveInfo SlaveListWidget::getSelectedSlave() const
{
    QModelIndexList selected = tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        return SlaveInfo();
    }

    int row = selected.first().row();
    return model->getSlaveAt(row);
}

int SlaveListWidget::getSelectedSlavePosition() const
{
    SlaveInfo slave = getSelectedSlave();
    return slave.position;
}

bool SlaveListWidget::hasSelection() const
{
    return tableView->selectionModel()->hasSelection();
}

void SlaveListWidget::setAutoResizeColumns(bool enable)
{
    if (enable) {
        tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    } else {
        tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    }
}

void SlaveListWidget::onSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected)
{
    Q_UNUSED(deselected);

    if (selected.isEmpty()) {
        return;
    }

    int row = selected.indexes().first().row();
    SlaveInfo slave = model->getSlaveAt(row);

    emit slaveSelected(slave.position, slave);
}

void SlaveListWidget::onDoubleClicked(const QModelIndex& index)
{
    if (!index.isValid()) {
        return;
    }

    SlaveInfo slave = model->getSlaveAt(index.row());
    emit slaveDoubleClicked(slave.position, slave);

    // Also emit view details request
    emit viewDetailsRequested(slave.position);
}

void SlaveListWidget::onCustomContextMenu(const QPoint& pos)
{
    // Get the index at the position
    QModelIndex index = tableView->indexAt(pos);

    // Enable/disable actions based on selection
    bool hasSelection = index.isValid();
    viewDetailsAction->setEnabled(hasSelection);
    resetSlaveAction->setEnabled(hasSelection);

    // Show context menu
    contextMenu->popup(tableView->viewport()->mapToGlobal(pos));
}

void SlaveListWidget::onViewDetails()
{
    if (!hasSelection()) {
        return;
    }

    int position = getSelectedSlavePosition();
    emit viewDetailsRequested(position);
}

void SlaveListWidget::onResetSlave()
{
    if (!hasSelection()) {
        return;
    }

    int position = getSelectedSlavePosition();
    emit resetSlaveRequested(position);
}

void SlaveListWidget::onRefresh()
{
    // Refresh is handled by the parent (MainWindow)
    // This just emits a signal that can be connected
    qDebug() << "Refresh requested from slave list";
}
