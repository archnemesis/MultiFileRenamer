#include "mainwindow.h"
#include "tabs/instructionstab.h"
#include "tabs/multifilerenamertab.h"
#include "tabs/tvshowrenamertab.h"

#include <QCloseEvent>
#include <QSettings>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    tabWidget = new QTabWidget(this);
    setCentralWidget(tabWidget);

    // Add tabs
    tabWidget->addTab(new MultiFileRenamerTab(), "Multi-File Renamer");
    tabWidget->addTab(new TvShowRenamerTab(), "TV Show Renamer");
    tabWidget->addTab(new InstructionsTab(), "Instructions");

    setWindowTitle("Multi File Renamer");

    QSettings settings("MultiFileRenamer", "MultiFileRenamer");
    settings.beginGroup("MainWindow");
    const QByteArray geometry = settings.value("geometry").toByteArray();
    settings.endGroup();

    if (!geometry.isEmpty() && restoreGeometry(geometry)) {
        return;
    }

    resize(800, 600);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    QSettings settings("MultiFileRenamer", "MultiFileRenamer");
    settings.beginGroup("MainWindow");
    settings.setValue("geometry", saveGeometry());
    settings.endGroup();

    QMainWindow::closeEvent(event);
}
