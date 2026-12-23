#include <QApplication>
#include <QDir>
#include <QFont>
#include <QStringList>
#include <QTimer>

#include "MainWindow.h"
#include "TraceCollector.h"
#include "UiCommon.h"

// Sentinel Grid — Cyber Network Monitor (Qt 6 GUI on the Phase 1 C++ core).
// Usage:
//   SentinelGrid                 launch the desktop application
//   SentinelGrid --smoke [dir]   offscreen smoke test, writes PNG screenshots
//                                and smoke_log.txt into dir (default: ./smoke_shots)
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Sentinel Grid");
    app.setApplicationDisplayName("Sentinel Grid — Cyber Network Monitor");
    app.setOrganizationName("Sentinel Grid");
    app.setStyle("Fusion");

    if (Ui::loadBundledFonts())
        app.setFont(QFont(Ui::sansFamily(), 10));
    app.setStyleSheet(Ui::appStyleSheet());

    bool smoke = false;
    QString smokeDir;
    const QStringList args = QCoreApplication::arguments();
    for (int i = 1; i < args.size(); i++) {
        if (args[i] == "--smoke") {
            smoke = true;
            if (i + 1 < args.size() && !args[i + 1].startsWith("--")) smokeDir = args[i + 1];
            break;
        }
    }
    if (smoke && smokeDir.isEmpty()) smokeDir = QDir::current().filePath("smoke_shots");

    // Capture traces from startup so Displays already holds the demo pipeline.
    TraceCollector::instance().setRecording(true);

    MainWindow window;
    window.preloadDemoState();
    window.show();

    if (smoke) {
        QTimer::singleShot(700, &app, [&window, smokeDir] {
            window.runSmoke(smokeDir);
            QApplication::exit(0);
        });
    }
    return app.exec();
}
