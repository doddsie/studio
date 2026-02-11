#ifndef SLAVEDETAILDIALOG_H
#define SLAVEDETAILDIALOG_H

#include <QDialog>
#include <QGroupBox>
#include <QLabel>
#include <QGridLayout>
#include "ethercat/slaveinfo.h"

/**
 * @brief Dialog for displaying detailed slave information
 *
 * Shows comprehensive information about a selected EtherCAT slave including:
 * - Device identification
 * - Current state
 * - PDO configuration
 * - Protocol support
 * - Distributed clocks
 * - Communication status
 */
class SlaveDetailDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SlaveDetailDialog(const SlaveInfo& slave, QWidget *parent = nullptr);
    ~SlaveDetailDialog();

private:
    void setupUI();
    QGroupBox* createDeviceInfoGroup();
    QGroupBox* createStateInfoGroup();
    QGroupBox* createPDOInfoGroup();
    QGroupBox* createProtocolInfoGroup();
    QGroupBox* createCommunicationInfoGroup();

    void addInfoRow(QGridLayout* layout, int& row, const QString& label, const QString& value);
    QString formatHex(uint32_t value, int width = 8);
    QString boolToYesNo(bool value);

    SlaveInfo slaveInfo;
};

#endif // SLAVEDETAILDIALOG_H
