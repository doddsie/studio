#include <QApplication>
#include <QMessageBox>
#include <QStyleFactory>
#include <QFile>
#include <QTextStream>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    // Create application instance
    QApplication app(argc, argv);

    // Set application metadata
    QApplication::setApplicationName("ddistudio");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("DDI");
    QApplication::setOrganizationDomain("ddistudio.org");

    // Set application style (Fusion looks good on all platforms)
    QApplication::setStyle(QStyleFactory::create("Fusion"));

    // Load and apply modern stylesheet
    QFile styleFile(":/styles/styles/modern.qss");
    if (styleFile.open(QFile::ReadOnly | QFile::Text)) {
        QTextStream stream(&styleFile);
        QString styleSheet = stream.readAll();
        app.setStyleSheet(styleSheet);
        styleFile.close();
    }

    try {
        // Create and show main window
        MainWindow mainWindow;
        mainWindow.show();

        // Run application event loop
        return app.exec();
    }
    catch (const std::exception& e) {
        // Handle any uncaught exceptions
        QMessageBox::critical(nullptr,
            "Fatal Error",
            QString("An unexpected error occurred:\n%1").arg(e.what()));
        return 1;
    }
    catch (...) {
        // Handle unknown exceptions
        QMessageBox::critical(nullptr,
            "Fatal Error",
            "An unknown error occurred. The application will now exit.");
        return 1;
    }
}
