#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QTextEdit>
#include <QSplitter>
#include <QTimer>
#include "ethercat/ethercatmaster.h"
#include "ethercat/networkscanner.h"
#include "ui/slavelistwidget.h"

// Forward declarations
class PDOMonitor;
class SDOBrowser;
class ConfigDialog;
class ConfigManager;
class DiagnosticWidget;
class PDOMappingEditor;
class DCConfigDialog;
class TopologyView;
class PerformanceProfiler;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Network menu actions
    void onSelectAdapter();
    void onScanNetwork();
    void onStartCommunication();
    void onStopCommunication();
    void onConfigurationManager();
    void onExit();

    // Tools menu actions
    void onSDOBrowser();
    void onPDOMonitor();
    void onPDOMappingEditor();
    void onDCConfiguration();
    void onDiagnostics();

    // View menu actions
    void onRefresh();
    void onTopologyView();
    void onPerformanceProfiler();

    // Help menu actions
    void onAbout();

    // EtherCAT event handlers
    void onScanStarted(const QString& adapter);
    void onSlaveDiscovered(int position, const SlaveInfo& info);
    void onScanCompleted(int slaveCount);
    void onScanError(const QString& error);
    void onEtherCATError(const QString& error);
    void onCommunicationStarted();
    void onCommunicationStopped();
    void onWorkingCounterChanged(int expected, int actual);

    // Slave list event handlers
    void onSlaveSelected(int position, const SlaveInfo& info);
    void onSlaveDoubleClicked(int position, const SlaveInfo& info);
    void onViewDetailsRequested(int position);
    void onResetSlaveRequested(int position);

    // Auto-refresh
    void onRefreshTimer();

private:
    enum class LogLevel {
        Info,
        Success,
        Warning,
        Error
    };

    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupCentralWidget();
    void updateNetworkState(const QString& state);
    void updateToolbarState();
    void logMessage(const QString& message, LogLevel level = LogLevel::Info);
    void updateSlaveList();

    Ui::MainWindow *ui;
    QLabel* statusLabel;
    QLabel* networkStateLabel;
    QSplitter* splitter;
    SlaveListWidget* slaveListWidget;
    QTextEdit* logWidget;
    PDOMonitor* pdoMonitor;
    SDOBrowser* sdoBrowser;
    ConfigDialog* configDialog;
    DiagnosticWidget* diagnosticWidget;
    PDOMappingEditor* pdoMappingEditor;
    DCConfigDialog* dcConfigDialog;
    TopologyView* topologyView;
    PerformanceProfiler* performanceProfiler;

    // EtherCAT components
    EtherCATMaster* ethercatMaster;
    NetworkScanner* networkScanner;
    ConfigManager* configManager;
    QString selectedAdapter;
    QVector<SlaveInfo> discoveredSlaves;

    // Auto-refresh
    QTimer* refreshTimer;
};

#endif // MAINWINDOW_H
