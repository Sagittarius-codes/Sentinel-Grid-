#include "SystemPage.h"
#include "TraceCollector.h"

#include <QCheckBox>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

static QString fileStateText(const QString &path, qint64 &sizeOut) {
    QFileInfo info(path);
    if (!info.exists() || !info.isFile()) {
        sizeOut = -1;
        return QStringLiteral("missing");
    }
    sizeOut = info.size();
    return QString("present · %1 byte%2 · modified %3")
        .arg(info.size()).arg(info.size() == 1 ? "" : "s")
        .arg(info.lastModified().toString("HH:mm:ss"));
}

SystemPage::SystemPage(const Ui::AppContext &ctx, QWidget *parent) : QWidget(parent), ctx_(ctx) {
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    // ---- state management toolbar ------------------------------------------
    QFrame *bar = Ui::makePanel();
    QHBoxLayout *barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(14, 9, 12, 9);
    barLay->setSpacing(8);
    barLay->addWidget(Ui::makeSectionTitle("State & persistence"));
    QLabel *sub = Ui::makeMuted("Six plain-text files in the working directory · simulated data only");
    barLay->addWidget(sub);
    barLay->addStretch(1);
    QPushButton *saveBtn = Ui::makePrimaryButton("Save state");
    QPushButton *loadBtn = Ui::makeGhostButton("Load state");
    QPushButton *resetBtn = Ui::makeDangerButton("Reset all state");
    saveBtn->setToolTip("saveAll(): writes devices.txt, edges.txt, events.txt, rules.txt, blacklist.txt, alerts.txt");
    loadBtn->setToolTip("loadAll(): validates all six files, rebuilds topology, events, rules, alerts and indexes");
    resetBtn->setToolTip("Restore the default topology, reset rules/indicators/alerts and clear events");
    barLay->addWidget(saveBtn);
    barLay->addWidget(loadBtn);
    barLay->addWidget(resetBtn);
    root->addWidget(bar);
    QObject::connect(saveBtn, &QPushButton::clicked, this, [this] { saveState(); });
    QObject::connect(loadBtn, &QPushButton::clicked, this, [this] { loadState(); });
    QObject::connect(resetBtn, &QPushButton::clicked, this, [this] { resetEverything(); });

    statusBanner_ = new QLabel("No system action performed yet in this session.");
    statusBanner_->setWordWrap(true);
    statusBanner_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    statusBanner_->setStyleSheet("color: #cfe3fb; font-size: 11px; background: #0a1424; "
                                 "border: 1px solid #172742; border-radius: 8px; padding: 8px 12px;");
    root->addWidget(statusBanner_);

    // ---- body split ---------------------------------------------------------
    QHBoxLayout *body = new QHBoxLayout();
    body->setSpacing(14);

    // Left column: files + log.
    QVBoxLayout *left = new QVBoxLayout();
    left->setSpacing(12);

    QFrame *filesPanel = Ui::makePanel();
    QVBoxLayout *filesLay = new QVBoxLayout(filesPanel);
    filesLay->setContentsMargins(14, 12, 14, 12);
    filesLay->setSpacing(7);
    QHBoxLayout *filesHead = new QHBoxLayout();
    filesHead->addWidget(Ui::makeSectionTitle("Persistence files"));
    filesHead->addStretch(1);
    QPushButton *refreshFilesBtn = Ui::makeGhostButton("Refresh file status");
    filesHead->addWidget(refreshFilesBtn);
    filesLay->addLayout(filesHead);
    filesTable_ = Ui::makeTable({"File", "Contents", "Status in working directory"});
    filesTable_->verticalHeader()->setDefaultSectionSize(27);
    filesTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    filesTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    filesTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    filesLay->addWidget(filesTable_, 1);
    QLabel *filesNote = Ui::makeMuted("Also written on demand from other pages: incident_<ip>.txt (Investigation), report_daily_D<day>.txt and report_weekly.txt (Analytics).");
    filesNote->setStyleSheet("color: #6f88a8; font-size: 10px; background: transparent;");
    filesNote->setWordWrap(true);
    filesLay->addWidget(filesNote);
    left->addWidget(filesPanel, 3);
    QObject::connect(refreshFilesBtn, &QPushButton::clicked, this, [this] {
        refreshFiles();
        ctx_.toast("Persistence file status refreshed.", "info");
    });

    QFrame *logPanel = Ui::makePanel();
    QVBoxLayout *logLay = new QVBoxLayout(logPanel);
    logLay->setContentsMargins(14, 12, 14, 12);
    logLay->setSpacing(7);
    logLay->addWidget(Ui::makeSectionTitle("Session action log"));
    logBox_ = new QPlainTextEdit();
    logBox_->setReadOnly(true);
    logBox_->setFont(QFont(Ui::monoFamily(), 9));
    logBox_->setMaximumHeight(150);
    logBox_->setMinimumHeight(84);
    logBox_->setPlaceholderText("Save / load / reset results are logged here as well as shown above.");
    logLay->addWidget(logBox_, 1);
    left->addWidget(logPanel, 2);
    body->addLayout(left, 3);

    // Right column: diagnostics + options.
    QVBoxLayout *right = new QVBoxLayout();
    right->setSpacing(12);

    QFrame *diagPanel = Ui::makePanel();
    QVBoxLayout *diagLay = new QVBoxLayout(diagPanel);
    diagLay->setContentsMargins(14, 12, 14, 12);
    diagLay->setSpacing(7);
    diagLay->addWidget(Ui::makeSectionTitle("Runtime diagnostics"));
    diagTable_ = Ui::makeTable({"Component", "Value"});
    diagTable_->verticalHeader()->setDefaultSectionSize(25);
    diagTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    diagTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    diagLay->addWidget(diagTable_, 1);
    right->addWidget(diagPanel, 3);

    QFrame *optionsPanel = Ui::makePanel();
    QVBoxLayout *optionsLay = new QVBoxLayout(optionsPanel);
    optionsLay->setContentsMargins(14, 12, 14, 12);
    optionsLay->setSpacing(8);
    optionsLay->addWidget(Ui::makeSectionTitle("Simulation options"));
    verboseCheck_ = new QCheckBox("Verbose trace to console (setTraceVerbose)");
    verboseCheck_->setToolTip("When checked, trace() prints each recorded line to stdout in addition to the sink. Useful when launching the GUI from a terminal.");
    recordCheck_ = new QCheckBox("Record traces for Displays (TraceCollector sink)");
    recordCheck_->setToolTip("Installs the sink used by the Displays page. Off means core trace() calls are silent.");
    optionsLay->addWidget(verboseCheck_);
    optionsLay->addWidget(recordCheck_);
    QPushButton *rebuildBtn = Ui::makeGhostButton("Rebuild all indexes from the event array");
    rebuildBtn->setToolTip("Clears the queue and rebuilds hash table, AVL time index and observed-IP trie from events[]");
    QPushButton *resetNetBtn = Ui::makeGhostButton("Restore default 16-device topology only");
    resetNetBtn->setToolTip("initTopology(): reconnect the seeded network, keeping events, rules and alerts");
    optionsLay->addWidget(rebuildBtn);
    optionsLay->addWidget(resetNetBtn);
    right->addWidget(optionsPanel, 2);

    QFrame *notePanel = Ui::makePanel();
    QVBoxLayout *noteLay = new QVBoxLayout(notePanel);
    noteLay->setContentsMargins(14, 12, 14, 12);
    noteLay->setSpacing(6);
    noteLay->addWidget(Ui::makeSectionTitle("Data notice"));
    dataNote_ = new QLabel();
    dataNote_->setWordWrap(true);
    dataNote_->setTextFormat(Qt::RichText);
    dataNote_->setStyleSheet("color: #9db3d1; font-size: 11px; background: transparent;");
    dataNote_->setText(
        "Sentinel Grid is a <b style='color:#e8f1fd'>simulation</b>. Every device, IP address, event, alert and analyst is generated "
        "in-process using seed <span style='font-family:\"JetBrains Mono\"; color:#38bdf8'>20261223u</span>; "
        "no sockets are opened and no real network traffic is inspected. The GUI shares the exact Phase 1 core "
        "(<span style='font-family:\"JetBrains Mono\"; color:#38bdf8'>trace.cpp, structures.cpp, monitor.cpp</span>) without changing "
        "its data structures.");
    noteLay->addWidget(dataNote_);
    right->addWidget(notePanel, 0);

    body->addLayout(right, 2);
    root->addLayout(body, 1);

    QObject::connect(verboseCheck_, &QCheckBox::toggled, this, [this](bool on) {
        if (verboseCheck_->property("syncing").toBool()) return;
        setTraceVerbose(on);
        ctx_.toast(on ? "Verbose trace printing enabled on stdout." : "Verbose trace printing disabled.", "info");
    });
    QObject::connect(recordCheck_, &QCheckBox::toggled, this, [this](bool on) {
        if (recordCheck_->property("syncing").toBool()) return;
        TraceCollector::instance().setRecording(on);
        ctx_.toast(on ? "Trace recording enabled for Displays." : "Trace recording paused (existing sessions are kept).", "info");
    });
    QObject::connect(rebuildBtn, &QPushButton::clicked, this, [this] {
        rebuildIndexesFromEvents();
        statusBanner_->setText(QString("Indexes rebuilt from events[]: %1 hash entries, %2 AVL nodes, %3 trie keys; incoming queue emptied.")
                                   .arg(hashEntryCount).arg(avlNodeCount()).arg(trieKeyCount(ipTrie)));
        logBox_->appendPlainText(statusBanner_->text());
        ctx_.toast("Hash table, AVL tree and observed-IP trie rebuilt from the event array.", "ok");
        if (ctx_.refreshAll) ctx_.refreshAll();
    });
    QObject::connect(resetNetBtn, &QPushButton::clicked, this, [this] {
        initTopology();
        statusBanner_->setText(QString("Default topology restored: %1 devices, %2 online.")
                                   .arg(deviceCount).arg(onlineDeviceCount()));
        logBox_->appendPlainText(statusBanner_->text());
        ctx_.toast("Default seeded topology restored.", "ok");
        if (ctx_.refreshAll) ctx_.refreshAll();
    });
}

// --------------------------------------------------------------- actions -----
void SystemPage::saveState() {
    string message;
    bool ok = saveAll(message);
    QString text = Ui::qs(message);
    statusBanner_->setText(QString("%1 — %2").arg(ok ? "SAVE OK" : "SAVE FAILED", text));
    logBox_->appendPlainText(QString("[%1] saveAll: %2").arg(QDateTime::currentDateTime().toString("HH:mm:ss"), text));
    ctx_.toast(text, ok ? "ok" : "error");
    refreshFiles();
    refreshDiagnostics();
}

void SystemPage::loadState() {
    string message;
    bool ok = loadAll(message);
    QString text = Ui::qs(message);
    statusBanner_->setText(QString("%1 — %2").arg(ok ? "LOAD OK" : "LOAD FAILED", text));
    logBox_->appendPlainText(QString("[%1] loadAll: %2").arg(QDateTime::currentDateTime().toString("HH:mm:ss"), text));
    ctx_.toast(text, ok ? "ok" : "error");
    if (ok && ctx_.refreshAll) ctx_.refreshAll();
    refreshFiles();
    refreshDiagnostics();
}

void SystemPage::resetEverything() {
    resetEvents();
    queueClear();
    hashClear();
    avlClear();
    trieClear(ipTrie);
    initTopology();
    initDetection();
    statusBanner_->setText("All state reset: default topology restored, events/queue/events indexes cleared, rules/indicators/analysts/alerts reset and history cleared.");
    logBox_->appendPlainText(QString("[%1] reset: %2").arg(QDateTime::currentDateTime().toString("HH:mm:ss"), statusBanner_->text()));
    ctx_.toast("Default state restored (events and alerts cleared).", "ok");
    if (ctx_.refreshAll) ctx_.refreshAll();
}

// --------------------------------------------------------------- refresh -----
void SystemPage::refreshFiles() {
    struct FileRow { const char *name; const char *contents; };
    static const FileRow rows[] = {
        {"devices.txt", "Device count, then id ip type online for every device"},
        {"edges.txt", "Undirected link count, then a b latency active"},
        {"events.txt", "All events: id, IPs, devices, time, type, service, severity"},
        {"rules.txt", "Duplicate interval and the six rules (threshold, window, severity, enabled)"},
        {"blacklist.txt", "Suspicious indicators stored in the suspicious trie"},
        {"alerts.txt", "Alert count, suppressed count, simNow and every alert record"}
    };
    QDir dir = QDir::current();
    filesTable_->setRowCount(0);
    for (const FileRow &row : rows) {
        qint64 size = -1;
        QString state = fileStateText(dir.filePath(QString::fromLatin1(row.name)), size);
        int r = filesTable_->rowCount();
        filesTable_->insertRow(r);
        filesTable_->setItem(r, 0, Ui::cell(QString::fromLatin1(row.name), true));
        filesTable_->setItem(r, 1, Ui::cell(QString::fromLatin1(row.contents)));
        QTableWidgetItem *st = Ui::cell(state);
        st->setForeground(size >= 0 ? Ui::Color::green() : Ui::Color::amber());
        filesTable_->setItem(r, 2, st);
    }
}

void SystemPage::refreshDiagnostics() {
    struct KV { QString key; QString value; };
    QVector<KV> items;
    items.append({"Topology", QString("%1 / %2 devices online").arg(onlineDeviceCount()).arg(deviceCount)});
    int links = 0, cut = 0;
    for (int i = 0; i < deviceCount; i++)
        for (AdjNode *n = devices[i].head; n; n = n->next)
            if (i < n->to) { links++; if (!n->active) cut++; }
    items.append({"Links", QString("%1 (%2 cut)").arg(links).arg(cut)});
    items.append({"Event array", QString("%1 / %2 slots").arg(eventCount).arg(MAX_EVENTS)});
    items.append({"Incoming FIFO queue", QString("%1 pending").arg(queueSize())});
    items.append({"Hash table", QString("%1 entries · %2 / %3 buckets · longest chain %4")
                                       .arg(hashEntryCount).arg(hashUsedBuckets()).arg(HASH_SIZE).arg(hashMaxChainLength())});
    items.append({"AVL time index", avlRoot ? QString("%1 nodes · height %2 · root %3")
                                                 .arg(avlNodeCount()).arg(avlHeight(avlRoot)).arg(Ui::formatTime(avlRoot->time))
                                           : QStringLiteral("empty")});
    items.append({"Observed-IP trie", QString("%1 keys · %2 nodes").arg(trieKeyCount(ipTrie)).arg(trieNodeCount(ipTrie))});
    items.append({"Suspicious trie", QString("%1 keys · %2 nodes").arg(trieKeyCount(suspiciousTrie)).arg(trieNodeCount(suspiciousTrie))});
    items.append({"Alerts", QString("%1 total · %2 in priority queue · %3 suppressed")
                                  .arg(alertCount).arg(alertHeapSize()).arg(suppressedAlertCount)});
    items.append({"Analysts", QString("%1 in circular ring (5 slots)").arg(analystRingSize())});
    items.append({"History stack", QString("%1 entries").arg(historyCount)});
    items.append({"Simulated clock", QString("%1 min (simNow)").arg(simNow)});
    TraceCollector &collector = TraceCollector::instance();
    items.append({"Trace collector", QString("%1 sessions · %2 records · recording %3")
                                          .arg(collector.sessionCount()).arg(collector.totalRecords())
                                          .arg(collector.recording() ? "ON" : "OFF")});
    items.append({"Working directory", QDir::currentPath()});

    diagTable_->setRowCount(items.size());
    for (int i = 0; i < items.size(); i++) {
        diagTable_->setItem(i, 0, Ui::cell(items[i].key));
        diagTable_->setItem(i, 1, Ui::cell(items[i].value, true));
    }
}

void SystemPage::syncToggles() {
    verboseCheck_->setProperty("syncing", true);
    recordCheck_->setProperty("syncing", true);
    recordCheck_->setChecked(TraceCollector::instance().recording());
    verboseCheck_->setProperty("syncing", false);
    recordCheck_->setProperty("syncing", false);
}

void SystemPage::refresh() {
    syncToggles();
    refreshFiles();
    refreshDiagnostics();
}
