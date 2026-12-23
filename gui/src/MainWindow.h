#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>
#include "UiCommon.h"

class QFrame;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTimer;

class DashboardPage;
class TopologyPage;
class EventsPage;
class DetectionPage;
class AlertsPage;
class InvestigationPage;
class AnalyticsPage;
class DisplaysPage;
class SystemPage;

// Main application shell: sidebar navigation, page title bar with global
// pipeline actions, stacked pages and a bottom-right toast overlay.
// All pages share one Ui::AppContext wired here to the core functions.
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(QWidget *parent = nullptr);

    // Startup helper: topology + detection defaults, 1,200 events, queue
    // processing and a full detection run (mirrors the console demo head).
    void preloadDemoState();

    void navigateTo(int index);
    void refreshAll();
    void showToast(const QString &message, const QString &kind);
    int currentPage() const { return currentPage_; }

    // Offscreen smoke test: cycles every page, captures screenshots and
    // exercises a few button-driven workflows. Returns the saved file paths.
    QStringList runSmoke(const QString &outDir);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void wireContext();
    void buildUi();
    void buildSidebar(QHBoxLayout *rootLay);
    void buildContent(QHBoxLayout *rootLay, QWidget *central);
    void refreshPage(int index);
    void updateChrome();
    void updateSubtitle();
    void positionToast();
    void doGenerateEvents();
    void doProcessQueue();
    void doRunDetection();
    void doSaveState();
    void doRunDemo();
    static QPushButton *findButton(QWidget *root, const QString &text);

    Ui::AppContext ctx_;

    QFrame *sidebar_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    QVector<QPushButton *> navButtons_;
    QVector<QPair<QString, QString>> titles_;

    QLabel *pageTitle_ = nullptr;
    QLabel *pageSubtitle_ = nullptr;
    QString subtitleFull_;
    QLabel *clockLabel_ = nullptr;

    QFrame *toast_ = nullptr;
    QLabel *toastLabel_ = nullptr;
    QTimer *toastTimer_ = nullptr;

    DashboardPage *dashboardPage_ = nullptr;
    TopologyPage *topologyPage_ = nullptr;
    EventsPage *eventsPage_ = nullptr;
    DetectionPage *detectionPage_ = nullptr;
    AlertsPage *alertsPage_ = nullptr;
    InvestigationPage *investigationPage_ = nullptr;
    AnalyticsPage *analyticsPage_ = nullptr;
    DisplaysPage *displaysPage_ = nullptr;
    SystemPage *systemPage_ = nullptr;

    int currentPage_ = 0;
};

#endif // MAINWINDOW_H
