#include "DashboardPage.h"
#include "widgets/BarChart.h"
#include "widgets/KpiCard.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

static QLabel *valueLabel(const QString &text = QStringLiteral("—")) {
    QLabel *l = new QLabel(text);
    l->setStyleSheet("color: #e8f1fd; font-size: 12px; font-weight: 500; background: transparent;");
    return l;
}

static QLabel *keyLabel(const QString &text) {
    QLabel *l = new QLabel(text);
    l->setStyleSheet("color: #7f93b0; font-size: 11px; background: transparent;");
    return l;
}

DashboardPage::DashboardPage(const Ui::AppContext &ctx, QWidget *parent) : QWidget(parent), ctx_(ctx) {
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(14);

    // ---- KPI row -----------------------------------------------------------
    QHBoxLayout *kpis = new QHBoxLayout();
    kpis->setSpacing(14);
    eventsCard_ = new KpiCard("Events indexed", "0", "No events generated yet",
                              Ui::Color::accent());
    openCard_ = new KpiCard("Open alerts in queue", "0", "No alerts raised yet",
                            Ui::Color::amber());
    riskCard_ = new KpiCard("High-risk alerts", "0", "High and Critical alerts",
                            Ui::Color::rose());
    avgCard_ = new KpiCard("Avg resolution", "—", "No closed alerts yet",
                           Ui::Color::green());
    kpis->addWidget(eventsCard_);
    kpis->addWidget(openCard_);
    kpis->addWidget(riskCard_);
    kpis->addWidget(avgCard_);
    root->addLayout(kpis);

    // ---- charts row --------------------------------------------------------
    QHBoxLayout *charts = new QHBoxLayout();
    charts->setSpacing(14);

    QFrame *hourlyPanel = Ui::makePanel();
    QVBoxLayout *hourlyLay = new QVBoxLayout(hourlyPanel);
    hourlyLay->setContentsMargins(16, 13, 16, 12);
    hourlyLay->setSpacing(4);
    QHBoxLayout *hourlyHead = new QHBoxLayout();
    hourlyHead->addWidget(Ui::makeSectionTitle("Hourly network activity"));
    hourlyHead->addStretch(1);
    hourlyHead->addWidget(Ui::makeMuted("All 7 simulated days · hour buckets 0–23"));
    hourlyLay->addLayout(hourlyHead);
    hourlyChart_ = new BarChart();
    hourlyChart_->setMinimumHeight(196);
    hourlyChart_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    hourlyLay->addWidget(hourlyChart_, 1);
    charts->addWidget(hourlyPanel, 3);

    QFrame *sevPanel = Ui::makePanel();
    QVBoxLayout *sevLay = new QVBoxLayout(sevPanel);
    sevLay->setContentsMargins(16, 13, 16, 12);
    sevLay->setSpacing(4);
    QHBoxLayout *sevHead = new QHBoxLayout();
    sevHead->addWidget(Ui::makeSectionTitle("Alert severity mix"));
    sevHead->addStretch(1);
    sevHead->addWidget(Ui::makeMuted("All alerts"));
    sevLay->addLayout(sevHead);
    severityChart_ = new BarChart();
    severityChart_->setMinimumHeight(160);
    sevLay->addWidget(severityChart_, 1);
    sevLegend_ = new QLabel();
    sevLegend_->setTextFormat(Qt::RichText);
    sevLegend_->setStyleSheet("font-size: 11px; background: transparent; color: #9db3d1;");
    sevLay->addWidget(sevLegend_);
    charts->addWidget(sevPanel, 2);
    root->addLayout(charts, 1);

    // ---- alerts + operational state ---------------------------------------
    QHBoxLayout *bottom = new QHBoxLayout();
    bottom->setSpacing(14);

    QFrame *alertsPanel = Ui::makePanel();
    QVBoxLayout *alertsLay = new QVBoxLayout(alertsPanel);
    alertsLay->setContentsMargins(16, 13, 16, 12);
    alertsLay->setSpacing(8);
    QHBoxLayout *alertsHead = new QHBoxLayout();
    alertsHead->addWidget(Ui::makeSectionTitle("High-priority alerts"));
    alertsHead->addStretch(1);
    emptyAlerts_ = Ui::makeMuted("No alerts yet — run detection to populate the queue.");
    alertsHead->addWidget(emptyAlerts_);
    QPushButton *openAlerts = Ui::makeGhostButton("Open Alerts →");
    QObject::connect(openAlerts, &QPushButton::clicked, this, [this] {
        if (ctx_.navigate) ctx_.navigate(4);
    });
    alertsHead->addWidget(openAlerts);
    alertsLay->addLayout(alertsHead);

    alertsTable_ = Ui::makeTable({"#", "Severity", "Rule", "Source IP", "Event time", "Status"});
    alertsTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    alertsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    alertsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    alertsTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    alertsTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    alertsTable_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    alertsTable_->setMinimumHeight(168);
    alertsLay->addWidget(alertsTable_, 1);
    bottom->addWidget(alertsPanel, 3);

    QFrame *statePanel = Ui::makePanel();
    QVBoxLayout *stateLay = new QVBoxLayout(statePanel);
    stateLay->setContentsMargins(16, 13, 16, 13);
    stateLay->setSpacing(9);
    stateLay->addWidget(Ui::makeSectionTitle("Operational state"));
    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(7);
    int row = 0;
    auto addRow = [&](const QString &k, QLabel *&target) {
        grid->addWidget(keyLabel(k), row, 0);
        target = valueLabel();
        grid->addWidget(target, row, 1, Qt::AlignRight);
        row++;
    };
    addRow("Devices online", stateDevices_);
    addRow("Active links", stateLinks_);
    addRow("Incoming FIFO queue", stateQueue_);
    addRow("Hash table", stateHash_);
    addRow("AVL time index", stateAvl_);
    addRow("Observed-IP trie", stateTrie_);
    addRow("Duplicates suppressed", stateSuppressed_);
    grid->setColumnStretch(1, 1);
    stateLay->addLayout(grid);
    stateLay->addStretch(1);

    QHBoxLayout *quick = new QHBoxLayout();
    quick->setSpacing(8);
    QPushButton *genBtn = Ui::makeGhostButton("Generate 1,200");
    QPushButton *procBtn = Ui::makeGhostButton("Process Queue");
    QPushButton *detBtn = Ui::makePrimaryButton("Run Detection");
    genBtn->setToolTip("Replace events and indexes with 1,200 fresh deterministic events");
    procBtn->setToolTip("Dequeue events into the hash table, AVL tree and observed-IP trie");
    detBtn->setToolTip("Evaluate all six rules and rebuild the alert priority queue");
    QObject::connect(genBtn, &QPushButton::clicked, this, [this] { if (ctx_.generateEvents) ctx_.generateEvents(); });
    QObject::connect(procBtn, &QPushButton::clicked, this, [this] { if (ctx_.processQueue) ctx_.processQueue(); });
    QObject::connect(detBtn, &QPushButton::clicked, this, [this] { if (ctx_.runDetection) ctx_.runDetection(); });
    quick->addWidget(genBtn);
    quick->addWidget(procBtn);
    quick->addWidget(detBtn, 1);
    stateLay->addLayout(quick);
    bottom->addWidget(statePanel, 2);

    root->addLayout(bottom, 1);
}

void DashboardPage::refresh() {
    // ---- KPIs --------------------------------------------------------------
    int pending = queueSize();
    eventsCard_->setValue(QString::number(eventCount));
    eventsCard_->setSubtitle(eventCount == 0
                                 ? QStringLiteral("No events generated yet — press Generate 1,200")
                                 : QString("%1 distinct timestamps · %2 queued")
                                       .arg(avlNodeCount()).arg(pending));

    int sev[5];
    alertSeverityCounts(sev);
    int closed = 0, highRisk = sev[SEV_HIGH] + sev[SEV_CRITICAL];
    for (int i = 0; i < alertCount; i++)
        if ((alerts[i].status == ALERT_RESOLVED || alerts[i].status == ALERT_FALSE_POSITIVE) &&
            alerts[i].resolvedTime >= 0)
            closed++;

    openCard_->setValue(QString::number(alertHeapSize()));
    openCard_->setSubtitle(alertCount == 0
                               ? QStringLiteral("No alerts raised yet — run detection")
                               : QString("%1 alerts total · %2 suppressed").arg(alertCount).arg(suppressedAlertCount));

    riskCard_->setValue(QString::number(highRisk));
    riskCard_->setSubtitle(highRisk == 0
                               ? QStringLiteral("No High or Critical alerts")
                               : QString("%1 Critical · %2 High · %3 Medium")
                                     .arg(sev[SEV_CRITICAL]).arg(sev[SEV_HIGH]).arg(sev[SEV_MEDIUM]));

    int avg = averageResolutionMinutes();
    if (avg < 0) {
        avgCard_->setValue(QStringLiteral("—"));
        avgCard_->setSubtitle(QStringLiteral("No closed alerts yet"));
    } else {
        avgCard_->setValue(QString("%1 min").arg(avg));
        avgCard_->setSubtitle(QString("%1 closed · %2 simulated analyst min")
                                  .arg(closed).arg(simNow));
    }

    // ---- hourly chart ------------------------------------------------------
    QStringList hourLabels;
    for (int h = 0; h < 24; h++) hourLabels << QString::number(h);
    if (eventCount == 0) {
        hourlyChart_->setData(hourLabels, QVector<int>(), Ui::Color::accent(), BarChart::Vertical);
    } else {
        int hourly[24];
        hourlyActivity(hourly);
        QVector<int> vals;
        for (int h = 0; h < 24; h++) vals.append(hourly[h]);
        hourlyChart_->setData(hourLabels, vals, Ui::Color::accent(), BarChart::Vertical);
    }

    // ---- severity chart ----------------------------------------------------
    QVector<int> sevVals;
    if (alertCount > 0) {
        sevVals << sev[SEV_LOW] << sev[SEV_MEDIUM] << sev[SEV_HIGH] << sev[SEV_CRITICAL];
    }
    severityChart_->setData({"Low", "Medium", "High", "Critical"}, sevVals, Ui::Color::amber(), BarChart::Vertical);
    sevLegend_->setText(QString(
        "<span style='color:#34d399'>● Low %1</span> &nbsp; "
        "<span style='color:#fbbf24'>● Medium %2</span> &nbsp; "
        "<span style='color:#fb923c'>● High %3</span> &nbsp; "
        "<span style='color:#fb7185'>● Critical %4</span>")
                            .arg(sev[SEV_LOW]).arg(sev[SEV_MEDIUM]).arg(sev[SEV_HIGH]).arg(sev[SEV_CRITICAL]));

    // ---- high-priority alerts table ---------------------------------------
    alertsTable_->setRowCount(0);
    if (alertCount > 0) {
        int order[MAX_ALERTS];
        int n = sortedAlertsBySeverity(order);
        int shown = 0;
        for (int i = 0; i < n && shown < 7; i++) {
            int idx = order[i];
            const Alert &a = alerts[idx];
            if (a.severity < SEV_HIGH) continue;
            int r = alertsTable_->rowCount();
            alertsTable_->insertRow(r);
            QTableWidgetItem *idItem = Ui::cell(QString("#%1").arg(a.id), true);
            alertsTable_->setItem(r, 0, idItem);
            QTableWidgetItem *sevItem = Ui::cell(Ui::severityText(a.severity));
            Ui::styleSeverityCell(sevItem, a.severity);
            alertsTable_->setItem(r, 1, sevItem);
            alertsTable_->setItem(r, 2, Ui::cell(Ui::ruleName(a.ruleId)));
            alertsTable_->setItem(r, 3, Ui::cell(Ui::qs(a.srcIp), true));
            alertsTable_->setItem(r, 4, Ui::cell(Ui::formatTime(a.time), true));
            QTableWidgetItem *st = Ui::cell(Ui::alertStatusText(a.status));
            Ui::styleStatusCell(st, a.status);
            alertsTable_->setItem(r, 5, st);
            shown++;
        }
    }
    emptyAlerts_->setVisible(alertCount == 0);

    // ---- operational state ------------------------------------------------
    int links = 0, activeLinks = 0;
    for (int i = 0; i < deviceCount; i++)
        for (AdjNode *n = devices[i].head; n; n = n->next)
            if (i < n->to) {
                links++;
                if (n->active) activeLinks++;
            }
    stateDevices_->setText(QString("%1 / %2 online").arg(onlineDeviceCount()).arg(deviceCount));
    stateLinks_->setText(QString("%1 / %2 active").arg(activeLinks).arg(links));
    stateQueue_->setText(eventCount == 0 ? QStringLiteral("empty")
                                         : (pending > 0 ? QString("%1 pending").arg(pending)
                                                        : QStringLiteral("drained (0 pending)")));
    stateHash_->setText(eventCount == 0
                            ? QStringLiteral("empty")
                            : QString("%1 IPs · %2 buckets").arg(hashEntryCount).arg(hashUsedBuckets()));
    stateAvl_->setText(eventCount == 0
                           ? QStringLiteral("empty")
                           : QString("%1 nodes · h %2").arg(avlNodeCount()).arg(avlHeight(avlRoot)));
    stateTrie_->setText(eventCount == 0 ? QStringLiteral("empty")
                                        : QString("%1 keys · %2 nodes")
                                              .arg(trieKeyCount(ipTrie)).arg(trieNodeCount(ipTrie)));
    stateSuppressed_->setText(QString("%1 alerts").arg(suppressedAlertCount));
}
