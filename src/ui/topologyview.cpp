#include "topologyview.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QGraphicsSceneMouseEvent>
#include <QFileDialog>
#include <QMessageBox>
#include <QCheckBox>
#include <QtMath>

// ============================================================================
// SlaveGraphicsItem Implementation
// ============================================================================

SlaveGraphicsItem::SlaveGraphicsItem(const SlaveInfo& info, QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , slaveInfo(info)
    , hovered(false)
{
    setFlag(QGraphicsItem::ItemIsSelectable);
    setAcceptHoverEvents(true);
    setCacheMode(DeviceCoordinateCache);
}

QRectF SlaveGraphicsItem::boundingRect() const
{
    return QRectF(-60, -40, 120, 80);
}

void SlaveGraphicsItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    painter->setRenderHint(QPainter::Antialiasing);

    // Background
    QColor bgColor = getStateColor();
    QRectF rect(-50, -30, 100, 60);

    if (hovered || isSelected()) {
        painter->setPen(QPen(Qt::blue, 3));
    } else {
        painter->setPen(QPen(Qt::black, 2));
    }

    painter->setBrush(bgColor);
    painter->drawRoundedRect(rect, 5, 5);

    // Position badge
    QRectF badge(-50, -30, 30, 20);
    painter->setBrush(Qt::darkGray);
    painter->drawRoundedRect(badge, 3, 3);
    painter->setPen(Qt::white);
    painter->setFont(QFont("Arial", 10, QFont::Bold));
    painter->drawText(badge, Qt::AlignCenter, QString::number(slaveInfo.position));

    // Slave name
    painter->setPen(Qt::black);
    painter->setFont(QFont("Arial", 9));
    QRectF nameRect(-45, -15, 90, 20);
    QString name = slaveInfo.name;
    if (name.length() > 12) {
        name = name.left(9) + "...";
    }
    painter->drawText(nameRect, Qt::AlignCenter, name);

    // State text
    painter->setFont(QFont("Arial", 8));
    QRectF stateRect(-45, 5, 90, 15);
    painter->drawText(stateRect, Qt::AlignCenter, getStateText());

    // Vendor/Product (small text)
    painter->setFont(QFont("Arial", 7));
    painter->setPen(Qt::darkGray);
    QRectF idRect(-45, 20, 90, 10);
    QString ids = QString("0x%1").arg(slaveInfo.productCode, 4, 16, QChar('0')).toUpper();
    painter->drawText(idRect, Qt::AlignCenter, ids);
}

void SlaveGraphicsItem::updateState(const SlaveInfo& info)
{
    slaveInfo = info;
    update();
}

QColor SlaveGraphicsItem::getStateColor() const
{
    switch (slaveInfo.currentState) {
        case EtherCATState::INIT:     return QColor(200, 200, 200);  // Gray
        case EtherCATState::PREOP:    return QColor(255, 255, 150);  // Light yellow
        case EtherCATState::BOOT:     return QColor(255, 200, 100);  // Orange
        case EtherCATState::SAFEOP:   return QColor(150, 200, 255);  // Light blue
        case EtherCATState::OP:       return QColor(150, 255, 150);  // Light green
        default:                      return QColor(255, 150, 150);  // Light red
    }
}

QString SlaveGraphicsItem::getStateText() const
{
    return ethercatStateToString(slaveInfo.currentState);
}

void SlaveGraphicsItem::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    Q_UNUSED(event);
    setSelected(true);
}

void SlaveGraphicsItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event)
{
    Q_UNUSED(event);
    // Signal will be emitted by TopologyView
}

void SlaveGraphicsItem::hoverEnterEvent(QGraphicsSceneHoverEvent* event)
{
    Q_UNUSED(event);
    hovered = true;
    update();
}

void SlaveGraphicsItem::hoverLeaveEvent(QGraphicsSceneHoverEvent* event)
{
    Q_UNUSED(event);
    hovered = false;
    update();
}

// ============================================================================
// ConnectionGraphicsItem Implementation
// ============================================================================

ConnectionGraphicsItem::ConnectionGraphicsItem(QGraphicsItem* from, QGraphicsItem* to, QGraphicsItem* parent)
    : QGraphicsItem(parent)
    , fromItem(from)
    , toItem(to)
{
    setZValue(-1);  // Draw behind slaves
}

QRectF ConnectionGraphicsItem::boundingRect() const
{
    QPointF p1 = fromItem->pos();
    QPointF p2 = toItem->pos();

    qreal minX = qMin(p1.x(), p2.x()) - 10;
    qreal minY = qMin(p1.y(), p2.y()) - 10;
    qreal maxX = qMax(p1.x(), p2.x()) + 10;
    qreal maxY = qMax(p1.y(), p2.y()) + 10;

    return QRectF(minX, minY, maxX - minX, maxY - minY);
}

void ConnectionGraphicsItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    painter->setRenderHint(QPainter::Antialiasing);

    QPointF p1 = fromItem->pos();
    QPointF p2 = toItem->pos();

    // Draw line
    painter->setPen(QPen(QColor(100, 100, 100), 2, Qt::SolidLine));
    painter->drawLine(p1, p2);

    // Draw arrow
    QLineF line(p1, p2);
    double angle = std::atan2(-line.dy(), line.dx());

    QPointF arrowP1 = p2 - QPointF(sin(angle + M_PI / 3) * 10,
                                    cos(angle + M_PI / 3) * 10);
    QPointF arrowP2 = p2 - QPointF(sin(angle + M_PI - M_PI / 3) * 10,
                                    cos(angle + M_PI - M_PI / 3) * 10);

    QPolygonF arrowHead;
    arrowHead << p2 << arrowP1 << arrowP2;
    painter->setBrush(QColor(100, 100, 100));
    painter->drawPolygon(arrowHead);
}

void ConnectionGraphicsItem::updatePosition()
{
    prepareGeometryChange();
    update();
}

// ============================================================================
// TopologyView Implementation
// ============================================================================

TopologyView::TopologyView(EtherCATMaster* master, QWidget* parent)
    : QWidget(parent)
    , graphicsView(nullptr)
    , scene(nullptr)
    , refreshButton(nullptr)
    , zoomInButton(nullptr)
    , zoomOutButton(nullptr)
    , zoomFitButton(nullptr)
    , exportButton(nullptr)
    , layoutComboBox(nullptr)
    , autoRefreshCheckBox(nullptr)
    , infoLabel(nullptr)
    , ethercatMaster(master)
    , refreshTimer(nullptr)
    , currentLayoutMode(HORIZONTAL)
{
    setupUI();
    setupConnections();

    // Create refresh timer
    refreshTimer = new QTimer(this);
    refreshTimer->setInterval(2000);  // 2 second refresh
    connect(refreshTimer, &QTimer::timeout, this, &TopologyView::onRefreshTimer);
}

TopologyView::~TopologyView()
{
    clear();
}

void TopologyView::setupUI()
{
    setWindowTitle("Network Topology");
    resize(1000, 700);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Top toolbar
    QHBoxLayout* toolbarLayout = new QHBoxLayout();

    refreshButton = new QPushButton("Refresh");
    toolbarLayout->addWidget(refreshButton);

    autoRefreshCheckBox = new QCheckBox("Auto-refresh");
    toolbarLayout->addWidget(autoRefreshCheckBox);

    toolbarLayout->addSpacing(20);

    QLabel* layoutLabel = new QLabel("Layout:");
    toolbarLayout->addWidget(layoutLabel);

    layoutComboBox = new QComboBox();
    layoutComboBox->addItem("Horizontal", HORIZONTAL);
    layoutComboBox->addItem("Vertical", VERTICAL);
    layoutComboBox->addItem("Circular", CIRCULAR);
    toolbarLayout->addWidget(layoutComboBox);

    toolbarLayout->addSpacing(20);

    zoomInButton = new QPushButton("Zoom In");
    toolbarLayout->addWidget(zoomInButton);

    zoomOutButton = new QPushButton("Zoom Out");
    toolbarLayout->addWidget(zoomOutButton);

    zoomFitButton = new QPushButton("Zoom Fit");
    toolbarLayout->addWidget(zoomFitButton);

    toolbarLayout->addSpacing(20);

    exportButton = new QPushButton("Export Image...");
    toolbarLayout->addWidget(exportButton);

    toolbarLayout->addStretch();

    mainLayout->addLayout(toolbarLayout);

    // Graphics view
    scene = new QGraphicsScene(this);
    scene->setBackgroundBrush(QColor(245, 245, 245));

    graphicsView = new QGraphicsView(scene);
    graphicsView->setRenderHint(QPainter::Antialiasing);
    graphicsView->setDragMode(QGraphicsView::ScrollHandDrag);
    graphicsView->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    mainLayout->addWidget(graphicsView);

    // Info label
    infoLabel = new QLabel("No network topology loaded");
    infoLabel->setAlignment(Qt::AlignCenter);
    infoLabel->setStyleSheet("color: #666; padding: 10px;");
    mainLayout->addWidget(infoLabel);
}

void TopologyView::setupConnections()
{
    connect(refreshButton, &QPushButton::clicked, this, &TopologyView::refreshTopology);
    connect(zoomInButton, &QPushButton::clicked, this, &TopologyView::zoomIn);
    connect(zoomOutButton, &QPushButton::clicked, this, &TopologyView::zoomOut);
    connect(zoomFitButton, &QPushButton::clicked, this, &TopologyView::zoomFit);
    connect(exportButton, &QPushButton::clicked, this, &TopologyView::exportImage);
    connect(layoutComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TopologyView::setLayoutMode);
    connect(autoRefreshCheckBox, &QCheckBox::toggled, this, &TopologyView::onAutoRefreshToggled);
}

void TopologyView::updateTopology(const QVector<SlaveInfo>& slaves)
{
    currentSlaves = slaves;
    createTopology();

    if (slaves.isEmpty()) {
        infoLabel->setText("No slaves found on network");
    } else {
        infoLabel->setText(QString("%1 slaves in network").arg(slaves.size()));
    }
}

void TopologyView::clear()
{
    // Clear slave items
    for (SlaveGraphicsItem* item : slaveItems) {
        scene->removeItem(item);
        delete item;
    }
    slaveItems.clear();

    // Clear connection items
    for (ConnectionGraphicsItem* item : connectionItems) {
        scene->removeItem(item);
        delete item;
    }
    connectionItems.clear();

    currentSlaves.clear();
    infoLabel->setText("Topology cleared");
}

void TopologyView::createTopology()
{
    // Clear existing items
    for (SlaveGraphicsItem* item : slaveItems) {
        scene->removeItem(item);
        delete item;
    }
    slaveItems.clear();

    for (ConnectionGraphicsItem* item : connectionItems) {
        scene->removeItem(item);
        delete item;
    }
    connectionItems.clear();

    if (currentSlaves.isEmpty()) {
        return;
    }

    // Create slave items
    for (const SlaveInfo& slave : currentSlaves) {
        SlaveGraphicsItem* item = new SlaveGraphicsItem(slave);
        scene->addItem(item);
        slaveItems.append(item);
    }

    // Apply layout
    switch (currentLayoutMode) {
        case HORIZONTAL:
            layoutHorizontal();
            break;
        case VERTICAL:
            layoutVertical();
            break;
        case CIRCULAR:
            layoutCircular();
            break;
    }

    // Create connections
    for (int i = 0; i < slaveItems.size() - 1; i++) {
        ConnectionGraphicsItem* conn = new ConnectionGraphicsItem(
            slaveItems[i], slaveItems[i + 1]);
        scene->addItem(conn);
        connectionItems.append(conn);
    }

    // Fit view
    zoomFit();
}

void TopologyView::layoutHorizontal()
{
    int spacing = 150;
    int y = 0;

    for (int i = 0; i < slaveItems.size(); i++) {
        int x = i * spacing;
        slaveItems[i]->setPos(x, y);
    }

    updateConnectionsPosition();
}

void TopologyView::layoutVertical()
{
    int spacing = 120;
    int x = 0;

    for (int i = 0; i < slaveItems.size(); i++) {
        int y = i * spacing;
        slaveItems[i]->setPos(x, y);
    }

    updateConnectionsPosition();
}

void TopologyView::layoutCircular()
{
    int radius = 200;
    QPointF center(0, 0);

    int count = slaveItems.size();
    double angleStep = 2 * M_PI / count;

    for (int i = 0; i < count; i++) {
        double angle = i * angleStep - M_PI / 2;  // Start from top
        qreal x = center.x() + radius * cos(angle);
        qreal y = center.y() + radius * sin(angle);
        slaveItems[i]->setPos(x, y);
    }

    updateConnectionsPosition();
}

void TopologyView::updateConnectionsPosition()
{
    for (ConnectionGraphicsItem* conn : connectionItems) {
        conn->updatePosition();
    }
}

void TopologyView::refreshTopology()
{
    if (!ethercatMaster || !ethercatMaster->isInitialized()) {
        QMessageBox::information(this, "Not Initialized",
            "EtherCAT master must be initialized to view topology");
        return;
    }

    QVector<SlaveInfo> slaves = ethercatMaster->getSlaves();
    updateTopology(slaves);
}

void TopologyView::zoomIn()
{
    graphicsView->scale(1.25, 1.25);
}

void TopologyView::zoomOut()
{
    graphicsView->scale(0.8, 0.8);
}

void TopologyView::zoomFit()
{
    graphicsView->fitInView(scene->itemsBoundingRect(), Qt::KeepAspectRatio);
}

void TopologyView::setLayoutMode(int mode)
{
    currentLayoutMode = mode;
    createTopology();
}

void TopologyView::exportImage()
{
    QString fileName = QFileDialog::getSaveFileName(this,
        "Export Topology Image",
        "network_topology.png",
        "PNG Image (*.png);;JPEG Image (*.jpg);;All Files (*)");

    if (fileName.isEmpty()) {
        return;
    }

    QRectF rect = scene->itemsBoundingRect();
    QImage image(rect.size().toSize(), QImage::Format_ARGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    scene->render(&painter, QRectF(), rect);
    painter.end();

    if (image.save(fileName)) {
        QMessageBox::information(this, "Export Complete",
            "Topology image exported successfully");
    } else {
        QMessageBox::warning(this, "Export Failed",
            "Could not save image file");
    }
}

void TopologyView::onAutoRefreshToggled(bool checked)
{
    if (checked) {
        refreshTimer->start();
    } else {
        refreshTimer->stop();
    }
}

void TopologyView::onRefreshTimer()
{
    refreshTopology();
}
