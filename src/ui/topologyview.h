#ifndef TOPOLOGYVIEW_H
#define TOPOLOGYVIEW_H

#include <QWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsItem>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QTimer>
#include "ethercat/ethercatmaster.h"
#include "ethercat/slaveinfo.h"

/**
 * @brief Graphics item representing an EtherCAT slave
 */
class SlaveGraphicsItem : public QGraphicsItem
{
public:
    SlaveGraphicsItem(const SlaveInfo& info, QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

    void updateState(const SlaveInfo& info);
    SlaveInfo getSlaveInfo() const { return slaveInfo; }

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event) override;
    void hoverEnterEvent(QGraphicsSceneHoverEvent* event) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent* event) override;

private:
    SlaveInfo slaveInfo;
    bool hovered;
    QColor getStateColor() const;
    QString getStateText() const;
};

/**
 * @brief Graphics item representing a connection between slaves
 */
class ConnectionGraphicsItem : public QGraphicsItem
{
public:
    ConnectionGraphicsItem(QGraphicsItem* from, QGraphicsItem* to, QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

    void updatePosition();

private:
    QGraphicsItem* fromItem;
    QGraphicsItem* toItem;
};

/**
 * @brief Network Topology View
 *
 * Visualizes the EtherCAT network topology with slaves and connections.
 */
class TopologyView : public QWidget
{
    Q_OBJECT

public:
    explicit TopologyView(EtherCATMaster* master, QWidget* parent = nullptr);
    ~TopologyView();

    /**
     * @brief Update topology with current slaves
     */
    void updateTopology(const QVector<SlaveInfo>& slaves);

    /**
     * @brief Clear topology view
     */
    void clear();

public slots:
    void refreshTopology();
    void zoomIn();
    void zoomOut();
    void zoomFit();
    void setLayoutMode(int mode);
    void exportImage();

signals:
    void slaveClicked(int position);
    void slaveDoubleClicked(int position);

private slots:
    void onAutoRefreshToggled(bool checked);
    void onRefreshTimer();

private:
    void setupUI();
    void setupConnections();
    void createTopology();
    void layoutHorizontal();
    void layoutVertical();
    void layoutCircular();
    void updateConnectionsPosition();

    // UI Components
    QGraphicsView* graphicsView;
    QGraphicsScene* scene;

    QPushButton* refreshButton;
    QPushButton* zoomInButton;
    QPushButton* zoomOutButton;
    QPushButton* zoomFitButton;
    QPushButton* exportButton;

    QComboBox* layoutComboBox;
    QCheckBox* autoRefreshCheckBox;

    QLabel* infoLabel;

    // Data
    EtherCATMaster* ethercatMaster;
    QVector<SlaveInfo> currentSlaves;
    QVector<SlaveGraphicsItem*> slaveItems;
    QVector<ConnectionGraphicsItem*> connectionItems;

    QTimer* refreshTimer;
    int currentLayoutMode;

    // Layout modes
    enum LayoutMode {
        HORIZONTAL = 0,
        VERTICAL = 1,
        CIRCULAR = 2
    };
};

#endif // TOPOLOGYVIEW_H
