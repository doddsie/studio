#ifndef PDOMAPPINGEDITOR_H
#define PDOMAPPINGEDITOR_H

#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QGroupBox>
#include <QLineEdit>
#include "config/networkconfig.h"
#include "ethercat/ethercatmaster.h"
#include "ethercat/pdoentry.h"

/**
 * @brief PDO Mapping Editor
 *
 * Allows customization of PDO mappings for slaves.
 * Users can add, remove, and modify PDO entries.
 */
class PDOMappingEditor : public QDialog
{
    Q_OBJECT

public:
    explicit PDOMappingEditor(EtherCATMaster* master, int slavePosition, QWidget* parent = nullptr);
    ~PDOMappingEditor();

    /**
     * @brief Get configured RxPDO mappings
     */
    QVector<PDOMapping> getRxPDOMappings() const { return rxPDOMappings; }

    /**
     * @brief Get configured TxPDO mappings
     */
    QVector<PDOMapping> getTxPDOMappings() const { return txPDOMappings; }

    /**
     * @brief Set PDO mappings
     */
    void setMappings(const QVector<PDOMapping>& rxPDO, const QVector<PDOMapping>& txPDO);

public slots:
    void applyMappings();

private slots:
    void onDirectionChanged(int index);
    void onAddEntry();
    void onRemoveEntry();
    void onEditEntry();
    void onMoveUp();
    void onMoveDown();
    void onImportFromESI();
    void onExportToFile();
    void onTableSelectionChanged();

private:
    void setupUI();
    void setupConnections();
    void updateTable();
    void updateButtons();
    bool validateMappings();

    // UI Components
    QComboBox* directionComboBox;
    QTableWidget* mappingTable;

    QPushButton* addButton;
    QPushButton* removeButton;
    QPushButton* editButton;
    QPushButton* moveUpButton;
    QPushButton* moveDownButton;
    QPushButton* importButton;
    QPushButton* exportButton;

    QPushButton* applyButton;
    QPushButton* okButton;
    QPushButton* cancelButton;

    QLabel* slaveInfoLabel;
    QLabel* totalSizeLabel;
    QLabel* statusLabel;

    // Data
    EtherCATMaster* ethercatMaster;
    int slavePos;
    QVector<PDOMapping> rxPDOMappings;
    QVector<PDOMapping> txPDOMappings;
    PDODirection currentDirection;
};

/**
 * @brief PDO Entry Edit Dialog
 *
 * Dialog for adding/editing individual PDO entries.
 */
class PDOEntryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PDOEntryDialog(QWidget* parent = nullptr);
    ~PDOEntryDialog();

    /**
     * @brief Get PDO mapping entry
     */
    PDOMapping getEntry() const;

    /**
     * @brief Set PDO mapping entry
     */
    void setEntry(const PDOMapping& mapping);

private:
    void setupUI();

    QSpinBox* indexSpinBox;
    QSpinBox* subIndexSpinBox;
    QSpinBox* bitLengthSpinBox;
    QLineEdit* nameEdit;
    QComboBox* dataTypeComboBox;
};

#endif // PDOMAPPINGEDITOR_H
