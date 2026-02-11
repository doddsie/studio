#ifndef ADAPTERSELECTDIALOG_H
#define ADAPTERSELECTDIALOG_H

#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QLabel>
#include "ethercat/networkscanner.h"

/**
 * @brief Dialog for selecting network adapter for EtherCAT communication
 *
 * Displays available network adapters and allows user to select one.
 */
class AdapterSelectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AdapterSelectDialog(QWidget *parent = nullptr);
    ~AdapterSelectDialog();

    /**
     * @brief Get the selected adapter name
     * @return Selected adapter system name, empty if none selected
     */
    QString getSelectedAdapter() const;

    /**
     * @brief Get the selected adapter description
     * @return Selected adapter full description
     */
    QString getSelectedAdapterDescription() const;

private slots:
    void onAdapterSelected(int index);
    void onRefresh();

private:
    void setupUI();
    void loadAdapters();

    QListWidget* adapterList;
    QPushButton* okButton;
    QPushButton* cancelButton;
    QPushButton* refreshButton;
    QLabel* infoLabel;

    QVector<NetworkAdapter> adapters;
    int selectedIndex;
};

#endif // ADAPTERSELECTDIALOG_H
