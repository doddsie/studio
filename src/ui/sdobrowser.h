#ifndef SDOBROWSER_H
#define SDOBROWSER_H

#include <QDialog>
#include <QTreeView>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QGroupBox>
#include "models/sdobrowsermodel.h"
#include "ethercat/ethercatmaster.h"

/**
 * @brief SDO Browser Dialog
 *
 * Browses and edits object dictionary entries via SDO protocol.
 * Displays entries in hierarchical tree view with read/write capabilities.
 */
class SDOBrowser : public QDialog
{
    Q_OBJECT

public:
    explicit SDOBrowser(EtherCATMaster* master, int slavePosition, QWidget* parent = nullptr);
    ~SDOBrowser();

public slots:
    void refresh();
    void readSelectedEntry();
    void writeSelectedEntry();
    void readAll();

signals:
    void sdoRead(int slave, uint16_t index, uint8_t subIndex, const QByteArray& data);
    void sdoWritten(int slave, uint16_t index, uint8_t subIndex, const QByteArray& data);

private slots:
    void onSelectionChanged();
    void onEntryModified(const SDOEntry& entry);
    void onReadClicked();
    void onWriteClicked();
    void onRefreshClicked();
    void onFilterTextChanged(const QString& text);

private:
    void setupUI();
    void setupConnections();
    void loadObjectDictionary();
    void updateDetailsPanel(const SDOEntry& entry);
    void performSDORead(uint16_t index, uint8_t subIndex);
    void performSDOWrite(const SDOEntry& entry);

    // UI Components
    QTreeView* treeView;
    SDOBrowserModel* model;

    // Control panel
    QPushButton* readButton;
    QPushButton* writeButton;
    QPushButton* refreshButton;
    QPushButton* readAllButton;
    QPushButton* closeButton;

    // Filter
    QLineEdit* filterEdit;

    // Details panel
    QLabel* indexLabel;
    QLabel* nameLabel;
    QLabel* typeLabel;
    QLabel* accessLabel;
    QLabel* sizeLabel;
    QLineEdit* valueEdit;
    QLabel* statusLabel;

    // Data
    EtherCATMaster* ethercatMaster;
    int slavePosition;
    QVector<SDOEntry> entries;
};

#endif // SDOBROWSER_H
