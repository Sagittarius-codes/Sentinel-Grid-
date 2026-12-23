#include "MainWindow.h"
#include "TraceCollector.h"
#include "pages/AlertsPage.h"
#include "pages/AnalyticsPage.h"
#include "pages/DashboardPage.h"
#include "pages/DetectionPage.h"
#include "pages/DisplaysPage.h"
#include "pages/EventsPage.h"
#include "pages/InvestigationPage.h"
#include "pages/SystemPage.h"
#include "pages/TopologyPage.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    resize(1500, 930);
    setMinimumSize(1220, 780);
    setWindowTitle("Sentinel Grid — Cyber Network Monitor");

    titles_ << qMakePair(QStringLiteral("Security operations overview"),
                         QStringLiteral("Live snapshot of the simulated network, alert queue and data-structure health"))
            << qMakePair(QStringLiteral("Network topology"),
                         QStringLiteral("Module 1 · adjacency list, BFS, DFS, Dijkstra and Prim on the seeded 16-device network"))
            << qMakePair(QStringLiteral("Event stream"),
                         QStringLiteral("Module 2 · 1,200 simulated events, FIFO queue, hash indexing, AVL time index and trie"))
            << qMakePair(QStringLiteral("Detection rules"),
                         QStringLiteral("Module 3 · six transparent rules, suspicious-indicator trie and duplicate suppression"))
            << qMakePair(QStringLiteral("Alert queue & workflow"),
                         QStringLiteral("Module 4 · min-heap priority queue, analyst ring, status updates, undo and history stack"))
            << qMakePair(QStringLiteral("Investigation"),
                         QStringLiteral("Module 5 · hash lookups, trie prefix search, adjacency neighbours, shortest paths, timeline & reports"))
            << qMakePair(QStringLiteral("Analytics & reports"),
                         QStringLiteral("Module 6 · charts, rankings, hourly/daily aggregates and text reports"))
            << qMakePair(QStringLiteral("Data-structure displays"),
                         QStringLiteral("Step-by-step replay of every traced operation captured by the trace sink"))
            << qMakePair(QStringLiteral("System & persistence"),
                         QStringLiteral("Save/load text files, reset state, file status and live runtime diagnostics"));

    // Pages read the core arrays while they build their widgets (for example
    // DetectionPage renders rule names, default severities and threshold
    // editors). Initialise the default topology and detection state first so
    // the widgets are constructed from real defaults instead of zeroed globals.
    initTopology();
    initDetection();

    wireContext();
    buildUi();
    navigateTo(0);
}

// ---------------------------------------------------------------- context ----
void MainWindow::wireContext() {
    ctx_.refreshAll = [this] { refreshAll(); };
    ctx_.toast = [this](const QString &message, const QString &kind) { showToast(message, kind); };
    ctx_.navigate = [this](int index) { navigateTo(index); };
    ctx_.generateEvents = [this] { doGenerateEvents(); };
    ctx_.processQueue = [this] { doProcessQueue(); };
    ctx_.runDetection = [this] { doRunDetection(); };
    ctx_.saveState = [this] { doSaveState(); };
}

// -------------------------------------------------------------------- UI -----
void MainWindow::buildUi() {
    QWidget *central = new QWidget();
    setCentralWidget(central);

    QHBoxLayout *rootLay = new QHBoxLayout(central);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    buildSidebar(rootLay);
    buildContent(rootLay, central);
}

void MainWindow::buildSidebar(QHBoxLayout *rootLay) {
    sidebar_ = new QFrame();
    sidebar_->setObjectName("sidebar");
    sidebar_->setFixedWidth(238);
    QVBoxLayout *lay = new QVBoxLayout(sidebar_);
    lay->setContentsMargins(16, 20, 16, 16);
    lay->setSpacing(6);

    // Brand block.
    QHBoxLayout *brand = new QHBoxLayout();
    brand->setSpacing(10);
    QLabel *logo = new QLabel("SG");
    logo->setFixedSize(40, 40);
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet("background-color: #0ea5e9; color: #03121e; border-radius: 11px; "
                        "font-family: 'Inter'; font-size: 15px; font-weight: 800;");
    QVBoxLayout *brandText = new QVBoxLayout();
    brandText->setSpacing(1);
    QLabel *brandTitle = new QLabel("Sentinel Grid");
    brandTitle->setObjectName("brandTitle");
    QLabel *brandTag = new QLabel("IDS SIMULATOR · QT 6");
    brandTag->setObjectName("brandTag");
    brandText->addWidget(brandTitle);
    brandText->addWidget(brandTag);
    brand->addWidget(logo);
    brand->addLayout(brandText, 1);
    lay->addLayout(brand);
    lay->addSpacing(16);

    QLabel *group = new QLabel("WORKSPACE");
    group->setStyleSheet("color: #4f6a8f; font-size: 10px; font-weight: 700; letter-spacing: 1px; padding-left: 6px;");
    lay->addWidget(group);
    lay->addSpacing(2);

    static const char *navNames[] = {"Dashboard", "Topology", "Events", "Detection", "Alerts",
                                     "Investigation", "Analytics", "Displays", "System"};
    for (int i = 0; i < 9; i++) {
        QString label = QString("%1  %2").arg(i + 1, 2, 10, QChar('0')).arg(QString::fromLatin1(navNames[i]));
        QPushButton *btn = new QPushButton(label);
        btn->setObjectName("navBtn");
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setMinimumHeight(36);
        QObject::connect(btn, &QPushButton::clicked, this, [this, i] { navigateTo(i); });
        navButtons_.append(btn);
        lay->addWidget(btn);
    }

    lay->addStretch(1);

    QPushButton *demoBtn = Ui::makeGhostButton("▶  Run full demo");
    demoBtn->setToolTip("Reset the network and detection state, generate 1,200 events, process the queue, run detection, "
                        "process 3 alerts, close 2 of them, write reports and save state");
    QObject::connect(demoBtn, &QPushButton::clicked, this, [this] { doRunDemo(); });
    lay->addWidget(demoBtn);
    lay->addSpacing(8);

    QLabel *foot = new QLabel("Simulated data only\nSeed 20261223u · 1,200 events\nCore C++17 + Qt 6 Widgets · Phase 2");
    foot->setObjectName("sidebarFoot");
    foot->setWordWrap(true);
    lay->addWidget(foot);

    rootLay->addWidget(sidebar_, 0);
}

void MainWindow::buildContent(QHBoxLayout *rootLay, QWidget *central) {
    QWidget *content = new QWidget();
    QVBoxLayout *contentLay = new QVBoxLayout(content);
    contentLay->setContentsMargins(0, 0, 0, 0);
    contentLay->setSpacing(0);

    // ---- top bar ------------------------------------------------------------
    QFrame *topbar = new QFrame();
    topbar->setObjectName("topbar");
    QHBoxLayout *topLay = new QHBoxLayout(topbar);
    topLay->setContentsMargins(22, 12, 22, 12);
    topLay->setSpacing(9);

    QVBoxLayout *titleLay = new QVBoxLayout();
    titleLay->setSpacing(2);
    pageTitle_ = new QLabel("Dashboard");
    pageTitle_->setObjectName("pageTitle");
    pageSubtitle_ = new QLabel();
    pageSubtitle_->setObjectName("pageSubtitle");
    pageSubtitle_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    pageSubtitle_->setMinimumWidth(0);
    titleLay->addWidget(pageTitle_);
    titleLay->addWidget(pageSubtitle_);
    topLay->addLayout(titleLay, 1);

    clockLabel_ = new QLabel("sim clock —");
    clockLabel_->setFont(QFont(Ui::monoFamily(), 9));
    clockLabel_->setStyleSheet("color: #9fc4ea; background: #0a1424; border: 1px solid #1c2d49; "
                               "border-radius: 8px; padding: 6px 10px;");
    topLay->addWidget(clockLabel_);

    QPushButton *genBtn = Ui::makeGhostButton("Generate 1,200");
    QPushButton *procBtn = Ui::makeGhostButton("Process queue");
    QPushButton *detBtn = Ui::makePrimaryButton("Run detection");
    genBtn->setToolTip("generateEvents(1200): deterministic stream with planted suspicious patterns, enqueued into the FIFO queue");
    procBtn->setToolTip("processEventQueue(): dequeue every event into the hash table, AVL time index and observed-IP trie");
    detBtn->setToolTip("runDetection(): evaluate all enabled rules, suppress duplicates and rebuild the alert priority queue");
    topLay->addWidget(genBtn);
    topLay->addWidget(procBtn);
    topLay->addWidget(detBtn);
    QObject::connect(genBtn, &QPushButton::clicked, this, [this] { doGenerateEvents(); });
    QObject::connect(procBtn, &QPushButton::clicked, this, [this] { doProcessQueue(); });
    QObject::connect(detBtn, &QPushButton::clicked, this, [this] { doRunDetection(); });
    contentLay->addWidget(topbar, 0);

    // ---- stacked pages ------------------------------------------------------
    QWidget *pageHost = new QWidget();
    QVBoxLayout *hostLay = new QVBoxLayout(pageHost);
    hostLay->setContentsMargins(22, 16, 22, 18);
    hostLay->setSpacing(0);
    stack_ = new QStackedWidget();
    dashboardPage_ = new DashboardPage(ctx_);
    topologyPage_ = new TopologyPage(ctx_);
    eventsPage_ = new EventsPage(ctx_);
    detectionPage_ = new DetectionPage(ctx_);
    alertsPage_ = new AlertsPage(ctx_);
    investigationPage_ = new InvestigationPage(ctx_);
    analyticsPage_ = new AnalyticsPage(ctx_);
    displaysPage_ = new DisplaysPage(ctx_);
    systemPage_ = new SystemPage(ctx_);
    stack_->addWidget(dashboardPage_);
    stack_->addWidget(topologyPage_);
    stack_->addWidget(eventsPage_);
    stack_->addWidget(detectionPage_);
    stack_->addWidget(alertsPage_);
    stack_->addWidget(investigationPage_);
    stack_->addWidget(analyticsPage_);
    stack_->addWidget(displaysPage_);
    stack_->addWidget(systemPage_);
    hostLay->addWidget(stack_, 1);
    contentLay->addWidget(pageHost, 1);

    rootLay->addWidget(content, 1);

    // ---- toast overlay (child of the central widget) ------------------------
    toast_ = new QFrame(central);
    toast_->setObjectName("toast");
    QHBoxLayout *toastLay = new QHBoxLayout(toast_);
    toastLay->setContentsMargins(12, 7, 12, 7);
    toastLabel_ = new QLabel();
    toastLabel_->setObjectName("toastLabel");
    toastLabel_->setWordWrap(true);
    toastLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    toastLay->addWidget(toastLabel_);
    toast_->hide();

    toastTimer_ = new QTimer(this);
    toastTimer_->setSingleShot(true);
    QObject::connect(toastTimer_, &QTimer::timeout, this, [this] { if (toast_) toast_->hide(); });
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    updateSubtitle();
    if (toast_ && toast_->isVisible()) positionToast();
}

// The top bar shares its row with the simulation clock and the pipeline
// buttons; long subtitles are elided with an ellipsis instead of being cut.
void MainWindow::updateSubtitle() {
    if (!pageSubtitle_) return;
    int avail = pageSubtitle_->width();
    if (avail < 40) {
        pageSubtitle_->setText(subtitleFull_);
        return;
    }
    QFontMetrics fm(pageSubtitle_->font());
    pageSubtitle_->setText(fm.elidedText(subtitleFull_, Qt::ElideRight, avail));
    pageSubtitle_->setToolTip(subtitleFull_);
}

void MainWindow::positionToast() {
    if (!toast_ || !centralWidget()) return;
    QWidget *c = centralWidget();
    int sideW = sidebar_ ? sidebar_->width() : 0;
    int x = sideW + (c->width() - sideW - toast_->width()) / 2;
    if (x < 12) x = 12;
    if (x + toast_->width() > c->width() - 12) x = qMax(12, c->width() - toast_->width() - 12);
    int y = c->height() - toast_->height() - 24;
    toast_->move(x, y);
}

void MainWindow::showToast(const QString &message, const QString &kind) {
    if (!toast_ || !toastLabel_) return;
    QColor border = Ui::Color::accent();
    QColor text = QColor("#bae6fd");
    if (kind == "ok") { border = Ui::Color::green(); text = QColor("#bbf7d0"); }
    else if (kind == "warn") { border = Ui::Color::amber(); text = QColor("#fde68a"); }
    else if (kind == "error") { border = Ui::Color::red(); text = QColor("#fecaca"); }
    else if (kind == "info") { border = Ui::Color::accent(); text = QColor("#bae6fd"); }

    toast_->setStyleSheet(QString("QFrame#toast { background-color: #0d1a2c; border: 1px solid %1; border-radius: 9px; }")
                              .arg(border.name()));
    toastLabel_->setStyleSheet(QString("color: %1; font-weight: 500; background: transparent;").arg(text.name()));
    toastLabel_->setText(message);

    QWidget *c = centralWidget();
    int maxW = c ? qMin(760, qMax(320, c->width() - 90)) : 760;
    // Generous horizontal slack (label margins + QSS padding + font-weight
    // rounding) so a single-line message never wraps its last word onto a
    // hidden second line.
    int w = toastLabel_->fontMetrics().horizontalAdvance(message) + 68;
    w = qBound(240, w, maxW);
    QFontMetrics fm(toastLabel_->font());
    QRect br = fm.boundingRect(QRect(0, 0, qMax(120, w - 36), 2000), Qt::TextWordWrap, message);
    int h = qMax(fm.height(), br.height()) + 24;
    toast_->setFixedSize(w, h);
    toast_->show();
    toast_->raise();
    positionToast();
    if (toastTimer_) toastTimer_->start(4600);
}

// -------------------------------------------------------------- navigation ----
void MainWindow::refreshPage(int index) {
    switch (index) {
        case 0: if (dashboardPage_) dashboardPage_->refresh(); break;
        case 1: if (topologyPage_) topologyPage_->refresh(); break;
        case 2: if (eventsPage_) eventsPage_->refresh(); break;
        case 3: if (detectionPage_) detectionPage_->refresh(); break;
        case 4: if (alertsPage_) alertsPage_->refresh(); break;
        case 5: if (investigationPage_) investigationPage_->refresh(); break;
        case 6: if (analyticsPage_) analyticsPage_->refresh(); break;
        case 7: if (displaysPage_) displaysPage_->refresh(); break;
        case 8: if (systemPage_) systemPage_->refresh(); break;
        default: break;
    }
}

void MainWindow::refreshAll() {
    for (int i = 0; i < 9; i++) refreshPage(i);
    updateChrome();
}

void MainWindow::updateChrome() {
    if (!clockLabel_) return;
    int sessions = TraceCollector::instance().sessionCount();
    clockLabel_->setText(QString("sim %1 min  ·  %2 open in PQ  ·  %3 trace sessions")
                             .arg(simNow).arg(alertHeapSize()).arg(sessions));
    if (navButtons_.size() > 4) {
        navButtons_[4]->setText(alertCount > 0 ? QString("05  Alerts  · %1 open").arg(alertHeapSize())
                                               : QStringLiteral("05  Alerts"));
    }
}

void MainWindow::navigateTo(int index) {
    if (!stack_ || index < 0 || index >= stack_->count()) return;
    currentPage_ = index;
    stack_->setCurrentIndex(index);
    for (int i = 0; i < navButtons_.size(); i++) navButtons_[i]->setChecked(i == index);
    if (index < titles_.size()) {
        subtitleFull_ = titles_[index].second;
        pageTitle_->setText(titles_[index].first);
        updateSubtitle();
    }
    refreshPage(index);
    updateChrome();
    if (toast_ && toast_->isVisible()) positionToast();
}

// ------------------------------------------------------------- pipeline -------
void MainWindow::preloadDemoState() {
    initTopology();
    initDetection();
    generateEvents(1200);
    processEventQueue();
    runDetection();
    refreshAll();
}

void MainWindow::doGenerateEvents() {
    int generated = generateEvents(1200);
    int pending = queueSize();
    refreshAll();
    showToast(QString("Generated %1 deterministic events (seed 20261223u) and filled the FIFO queue with %2 pending event(s).")
                  .arg(generated).arg(pending), "ok");
}

void MainWindow::doProcessQueue() {
    if (eventCount == 0) {
        showToast("No events yet — generate the 1,200-event stream first.", "warn");
        return;
    }
    if (queueSize() == 0) {
        showToast("Incoming FIFO queue is already empty — every event is indexed.", "info");
        return;
    }
    int processed = processEventQueue();
    refreshAll();
    showToast(QString("Processed %1 events: hash table %2 IPs, AVL tree %3 time nodes (height %4), observed-IP trie %5 keys.")
                  .arg(processed).arg(hashEntryCount).arg(avlNodeCount())
                  .arg(avlRoot ? avlHeight(avlRoot) : 0).arg(trieKeyCount(ipTrie)), "ok");
}

void MainWindow::doRunDetection() {
    if (eventCount == 0) {
        showToast("No events yet — generate events before running detection.", "warn");
        return;
    }
    int created = runDetection();
    refreshAll();
    showToast(QString("Detection finished: %1 alerts created, %2 duplicates suppressed; priority queue holds %3 open alert(s).")
                  .arg(created).arg(suppressedAlertCount).arg(alertHeapSize()), "ok");
}

void MainWindow::doSaveState() {
    string message;
    bool ok = saveAll(message);
    refreshAll();
    showToast(Ui::qs(message), ok ? "ok" : "error");
}

void MainWindow::doRunDemo() {
    initTopology();
    initDetection();
    generateEvents(1200);
    processEventQueue();
    int created = runDetection();

    int idxs[3] = {-1, -1, -1};
    for (int k = 0; k < 3; k++) idxs[k] = processNextAlert();
    if (idxs[0] >= 0) updateAlertStatus(idxs[0], ALERT_RESOLVED);
    if (idxs[1] >= 0) updateAlertStatus(idxs[1], ALERT_FALSE_POSITIVE);

    string fileName;
    bool incidentOk = writeIncidentReport("203.0.113.66", fileName);
    bool weeklyOk = writeWeeklyReport(fileName);
    string saveMsg;
    bool saveOk = saveAll(saveMsg);

    refreshAll();
    showToast(QString("Full demo complete: %1 alerts (%2 duplicates suppressed), 3 processed in priority order, 2 closed, reports saved (%3/%4), state saved (%5).")
                  .arg(created).arg(suppressedAlertCount)
                  .arg(incidentOk ? "incident" : "incident failed")
                  .arg(weeklyOk ? "weekly" : "weekly failed")
                  .arg(saveOk ? "ok" : "failed"), "ok");
}

// ------------------------------------------------------------- smoke test -----
QPushButton *MainWindow::findButton(QWidget *root, const QString &text) {
    if (!root) return nullptr;
    const QList<QPushButton *> buttons = root->findChildren<QPushButton *>();
    for (QPushButton *b : buttons)
        if (b->text() == text) return b;
    return nullptr;
}

QStringList MainWindow::runSmoke(const QString &outDir) {
    QStringList saved;
    QDir dir(outDir);
    if (!dir.exists()) QDir().mkpath(outDir);

    auto shot = [&](const QString &name) {
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        QString path = dir.filePath(name);
        if (grab().save(path)) saved << path;
    };

    // ---- 1) one screenshot of every page in its default state ----------------
    static const char *slugs[] = {"dashboard", "topology", "events", "detection", "alerts",
                                  "investigation", "analytics", "displays", "system"};
    for (int i = 0; i < 9 && i < stack_->count(); i++) {
        navigateTo(i);
        shot(QString("%1_%2.png").arg(i + 1, 2, 10, QChar('0')).arg(QString::fromLatin1(slugs[i])));
    }

    // ---- 2) Events: hash lookup for 203.0.113.66 -----------------------------
    navigateTo(2);
    QLineEdit *ipEdit = nullptr;
    if (eventsPage_) {
        for (QLineEdit *e : eventsPage_->findChildren<QLineEdit *>())
            if (e->placeholderText().contains("IP address")) { ipEdit = e; break; }
    }
    if (ipEdit) ipEdit->setText("203.0.113.66");
    if (QPushButton *b = findButton(eventsPage_, "Search IP (hash)")) b->click();
    shot("10_events_search_ip.png");

    // ---- 3) Topology: run the default BFS from the selected source ------------
    navigateTo(1);
    if (QPushButton *b = findButton(topologyPage_, "Run algorithm")) b->click();
    shot("11_topology_bfs.png");

    // ---- 4) Detection: rerun detection from the top bar ------------------------
    navigateTo(3);
    if (QPushButton *b = findButton(this, "Run detection")) b->click();
    shot("12_detection_rerun.png");

    // ---- 5) Alerts: process the top alert, then resolve it ---------------------
    navigateTo(4);
    if (QPushButton *b = findButton(alertsPage_, "Process Next Alert")) b->click();
    QCoreApplication::processEvents();
    if (QPushButton *b = findButton(alertsPage_, "Resolve")) b->click();
    shot("13_alerts_after_resolve.png");

    // ---- 6) Investigation: generate the incident report for the default IP ----
    navigateTo(5);
    if (QPushButton *b = findButton(investigationPage_, "Generate report")) b->click();
    shot("14_investigation_report.png");

    // ---- 7) Analytics: write the weekly report --------------------------------
    navigateTo(6);
    if (QPushButton *b = findButton(analyticsPage_, "Write weekly report")) b->click();
    shot("15_analytics_weekly_report.png");

    // ---- 8) Displays: replay the newest recorded session a few steps ----------
    navigateTo(7);
    for (int k = 0; k < 3; k++) {
        if (QPushButton *b = findButton(displaysPage_, "Next ▶")) b->click();
        QCoreApplication::processEvents();
    }
    shot("16_displays_replay.png");

    // ---- 9) System: save state and capture the refreshed file table -----------
    navigateTo(8);
    if (QPushButton *b = findButton(systemPage_, "Save state")) b->click();
    shot("17_system_saved.png");

    // ---- 10) Dashboard after the workflow changes ------------------------------
    navigateTo(0);
    shot("18_dashboard_updated.png");

    // ---- smoke log -------------------------------------------------------------
    QStringList log;
    log << "Sentinel Grid GUI smoke test";
    log << QString("devices: %1 (%2 online)").arg(deviceCount).arg(onlineDeviceCount());
    log << QString("events: %1, queue: %2").arg(eventCount).arg(queueSize());
    log << QString("hash entries: %1, AVL nodes: %2 (height %3), observed trie keys: %4")
               .arg(hashEntryCount).arg(avlNodeCount()).arg(avlRoot ? avlHeight(avlRoot) : 0).arg(trieKeyCount(ipTrie));
    int idxArr[MAX_EVENTS];
    int ipCount = collectEventsForIp("203.0.113.66", idxArr);
    log << QString("hash lookup 203.0.113.66: %1 events").arg(ipCount);
    int st[4] = {0, 0, 0, 0};
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].status >= 0 && alerts[i].status <= 3) st[alerts[i].status]++;
    log << QString("alerts: %1, suppressed: %2, heap: %3, history: %4, simNow: %5")
               .arg(alertCount).arg(suppressedAlertCount).arg(alertHeapSize()).arg(historyCount).arg(simNow);
    log << QString("statuses: Open %1, Investigating %2, Resolved %3, FalsePositive %4")
               .arg(st[0]).arg(st[1]).arg(st[2]).arg(st[3]);
    TraceCollector &collector = TraceCollector::instance();
    std::vector<TraceSession> snap = collector.snapshot();
    log << QString("trace sessions: %1, records: %2, recording: %3")
               .arg(collector.sessionCount()).arg(collector.totalRecords()).arg(collector.recording() ? "on" : "off");
    if (!snap.empty()) {
        const TraceSession &last = snap.back();
        log << QString("newest trace session: %1 (%2 steps)").arg(last.title()).arg((int)last.steps.size());
    }
    log << QString("files in working dir: devices=%1 edges=%2 events=%3 rules=%4 blacklist=%5 alerts=%6")
               .arg(QFileInfo::exists("devices.txt")).arg(QFileInfo::exists("edges.txt"))
               .arg(QFileInfo::exists("events.txt")).arg(QFileInfo::exists("rules.txt"))
               .arg(QFileInfo::exists("blacklist.txt")).arg(QFileInfo::exists("alerts.txt"));
    log << QString("reports in working dir: incident_203.0.113.66=%1 weekly=%2")
               .arg(QFileInfo::exists("incident_203.0.113.66.txt")).arg(QFileInfo::exists("report_weekly.txt"));

    // ---- 11) Rule editing round-trip: lower the three thresholds to 1, apply --
    // and rerun detection. This exercises the threshold spin boxes, the
    // "Apply rule changes" action and the rule fields read by runDetection().
    navigateTo(3);
    QList<QSpinBox *> thresholdSpins;
    for (QSpinBox *sp : detectionPage_->findChildren<QSpinBox *>())
        if (sp->toolTip().contains("Minimum matching events")) thresholdSpins << sp;
    int beforeEditAlerts = alertCount;
    int beforeEditSuppressed = suppressedAlertCount;
    bool ruleEditApplied = false;
    if (thresholdSpins.size() == 3) {
        for (QSpinBox *sp : thresholdSpins) sp->setValue(1);
        if (QPushButton *b = findButton(detectionPage_, "Apply rule changes")) b->click();
        ruleEditApplied = (rules[1].threshold == 1 && rules[2].threshold == 1 && rules[5].threshold == 1);
        navigateTo(3);
        if (QPushButton *b = findButton(this, "Run detection")) b->click();
    }
    shot("19_detection_edited_rules.png");
    log << QString("rule edit test: threshold spin boxes=%1, applied=%2, alerts %3 -> %4, suppressed %5 -> %6")
               .arg(thresholdSpins.size()).arg(ruleEditApplied ? "yes" : "no")
               .arg(beforeEditAlerts).arg(alertCount)
               .arg(beforeEditSuppressed).arg(suppressedAlertCount);
    log << QString("screenshots saved: %1").arg(saved.size());

    QString logPath = dir.filePath("smoke_log.txt");
    QFile f(logPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&f);
        for (const QString &line : log) out << line << "\n";
        for (const QString &s : saved) out << "shot: " << s << "\n";
        f.close();
        saved << logPath;
    }
    return saved;
}
