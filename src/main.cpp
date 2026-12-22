#include "MainWindow.h"
#include "TaskManager.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFile>
#include <QIcon>
#include <QStyleFactory>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("SmartPriorityTaskManager"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));
    app.setOrganizationName(QStringLiteral("SEProject"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon.png")));

    // Fusion provides consistent cross-platform styling for our QSS Light/Dark themes
    if (QStyleFactory::keys().contains(QStringLiteral("Fusion"))) {
        app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    }

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Smart Priority Task Manager (C++ & Qt6)"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption themeOpt(QStringLiteral("theme"), QStringLiteral("Theme override: light or dark."), QStringLiteral("mode"));
    QCommandLineOption tabOpt(QStringLiteral("tab"), QStringLiteral("Initial tab: 0=Table, 1=Board, 2=Analytics."), QStringLiteral("index"));
    QCommandLineOption dataOpt(QStringLiteral("data"), QStringLiteral("Custom JSON storage file path."), QStringLiteral("path"));
    parser.addOption(themeOpt);
    parser.addOption(tabOpt);
    parser.addOption(dataOpt);
    parser.process(app);

    sptm::TaskManager manager;
    if (parser.isSet(dataOpt)) {
        manager.setStoragePath(parser.value(dataOpt));
    }

    if (QFile::exists(manager.storagePath())) {
        manager.loadFromJson(manager.storagePath());
    } else {
        // First run: seed helpful sample tasks so the user immediately sees Smart Priority in action
        manager.loadSampleTasks(true);
    }

    sptm::MainWindow window(&manager);
    if (parser.isSet(themeOpt)) {
        const QString mode = parser.value(themeOpt).toLower();
        if (mode == QStringLiteral("dark")) window.setThemeMode(sptm::ThemeMode::Dark);
        else if (mode == QStringLiteral("light")) window.setThemeMode(sptm::ThemeMode::Light);
    }
    if (parser.isSet(tabOpt)) {
        window.setContentPage(parser.value(tabOpt).toInt());
    }

    window.show();
    return app.exec();
}
