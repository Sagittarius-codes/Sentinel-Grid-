#include "AnalyticsPage.h"
#include "widgets/BarChart.h"
#include "widgets/KpiCard.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

AnalyticsPage::AnalyticsPage(const Ui::AppContext &ctx, QWidget *parent) : QWidget(parent), ctx_(ctx) {
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    // ---- reports toolbar ----------------------------------------------------
    QFrame *bar = Ui::makePanel();
    QHBoxLayout *barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(14, 9, 12, 9);
    barLay->setSpacing(8);
    barLay->addWidget(Ui::makeSectionTitle("Reports"));
    QLabel *barNote = Ui::makeMuted("Plain-text summaries written to the working directory:");
    barNote->setWordWrap(false);
    barLay->addWidget(barNote, 1);
    dayCombo_ = new QComboBox();
    for (int d = 1; d <= 7; d++) dayCombo_->addItem(QString("Day %1").arg(d));
    QPushButton *dailyBtn = Ui::makeGhostButton("Write daily report");
    QPushButton *weeklyBtn = Ui::makePrimaryButton("Write weekly report");
    dailyBtn->setToolTip("Writes report_daily_D<day>.txt for the selected simulated day");
    weeklyBtn->setToolTip("Writes report_weekly.txt covering all 7 simulated days");
    barLay->addWidget(dayCombo_);
    barLay->addWidget(dailyBtn);
    barLay->addWidget(weeklyBtn);
    root->addWidget(bar);
    QObject::connect(dailyBtn, &QPushButton::clicked, this, [this] { writeDaily(); });
    QObject::connect(weeklyBtn, &QPushButton::clicked, this, [this] { writeWeekly(); });

    reportResult_ = new QLabel("No report generated in this session. Reports are plain text files written to the current working directory.");
    reportResult_->setWordWrap(true);
    reportResult_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    reportResult_->setStyleSheet("color: #9fc4ea; font-family: 'JetBrains Mono'; font-size: 11px; "
                                 "background: #0a1424; border: 1px solid #172742; border-radius: 8px; padding: 8px 11px;");
    root->addWidget(reportResult_);

    // ---- KPI row ------------------------------------------------------------
    QHBoxLayout *kpis = new QHBoxLayout();
    kpis->setSpacing(14);
    eventsCard_ = new KpiCard("Total events", "0", "No events generated yet", Ui::Color::accent());
    alertsCard_ = new KpiCard("Total alerts", "0", "No detection run yet", Ui::Color::amber());
    riskCard_ = new KpiCard("High-risk alerts", "0", "High and Critical", Ui::Color::rose());
    avgCard_ = new KpiCard("Avg resolution", "—", "No closed alerts yet", Ui::Color::green());
    kpis->addWidget(eventsCard_);
    kpis->addWidget(alertsCard_);
    kpis->addWidget(riskCard_);
    kpis->addWidget(avgCard_);
    root->addLayout(kpis);

    // ---- charts row ---------------------------------------------------------
    QHBoxLayout *charts = new QHBoxLayout();
    charts->setSpacing(14);

    QFrame *hourlyPanel = Ui::makePanel();
    QVBoxLayout *hourlyLay = new QVBoxLayout(hourlyPanel);
    hourlyLay->setContentsMargins(14, 11, 14, 10);
    hourlyLay->setSpacing(4);
    QHBoxLayout *hourlyHead = new QHBoxLayout();
    hourlyHead->addWidget(Ui::makeSectionTitle("Hourly activity"));
    hourlyHead->addStretch(1);
    hourlyHead->addWidget(Ui::makeMuted("All 7 days · hour buckets 0–23"));
    hourlyLay->addLayout(hourlyHead);
    hourlyChart_ = new BarChart();
    hourlyChart_->setMinimumHeight(170);
    hourlyLay->addWidget(hourlyChart_, 1);
    charts->addWidget(hourlyPanel, 3);

    QFrame *dailyPanel = Ui::makePanel();
    QVBoxLayout *dailyLay = new QVBoxLayout(dailyPanel);
    dailyLay->setContentsMargins(14, 11, 14, 10);
    dailyLay->setSpacing(4);
    QHBoxLayout *dailyHead = new QHBoxLayout();
    dailyHead->addWidget(Ui::makeSectionTitle("Events per simulated day"));
    dailyHead->addStretch(1);
    dailyLay->addLayout(dailyHead);
    dailyChart_ = new BarChart();
    dailyChart_->setMinimumHeight(170);
    dailyLay->addWidget(dailyChart_, 1);
    charts->addWidget(dailyPanel, 2);

    QFrame *rulePanel = Ui::makePanel();
    QVBoxLayout *ruleLay = new QVBoxLayout(rulePanel);
    ruleLay->setContentsMargins(14, 11, 14, 10);
    ruleLay->setSpacing(4);
    QHBoxLayout *ruleHead = new QHBoxLayout();
    ruleHead->addWidget(Ui::makeSectionTitle("Alerts by rule"));
    ruleHead->addStretch(1);
    ruleLay->addLayout(ruleHead);
    ruleChart_ = new BarChart();
    ruleChart_->setMinimumHeight(170);
    ruleLay->addWidget(ruleChart_, 1);
    charts->addWidget(rulePanel, 2);
    root->addLayout(charts, 2);

    // ---- rankings row -------------------------------------------------------
    QHBoxLayout *bottom = new QHBoxLayout();
    bottom->setSpacing(14);

    QFrame *ipsPanel = Ui::makePanel();
    QVBoxLayout *ipsLay = new QVBoxLayout(ipsPanel);
    ipsLay->setContentsMargins(14, 11, 14, 11);
    ipsLay->setSpacing(7);
    QHBoxLayout *ipsHead = new QHBoxLayout();
    ipsHead->addWidget(Ui::makeSectionTitle("Top alert-generating IPs"));
    ipsHead->addStretch(1);
    topIpsEmpty_ = Ui::makeMuted("No alerts yet — run detection first.");
    ipsHead->addWidget(topIpsEmpty_);
    ipsLay->addLayout(ipsHead);
    topIpsTable_ = Ui::makeTable({"Rank", "Source IP", "Alerts", "Share"});
    topIpsTable_->verticalHeader()->setDefaultSectionSize(27);
    topIpsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    topIpsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    topIpsTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    topIpsTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    ipsLay->addWidget(topIpsTable_, 1);
    bottom->addWidget(ipsPanel, 1);

    QFrame *devPanel = Ui::makePanel();
    QVBoxLayout *devLay = new QVBoxLayout(devPanel);
    devLay->setContentsMargins(14, 11, 14, 11);
    devLay->setSpacing(7);
    QHBoxLayout *devHead = new QHBoxLayout();
    devHead->addWidget(Ui::makeSectionTitle("Device event volume"));
    devHead->addStretch(1);
    statusSummary_ = Ui::makeMuted("No events yet.");
    devHead->addWidget(statusSummary_);
    devLay->addLayout(devHead);
    deviceTable_ = Ui::makeTable({"Rank", "Device", "Events", "Share"});
    deviceTable_->verticalHeader()->setDefaultSectionSize(27);
    deviceTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    deviceTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    deviceTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    deviceTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    devLay->addWidget(deviceTable_, 1);
    bottom->addWidget(devPanel, 1);
    root->addLayout(bottom, 2);
}

// --------------------------------------------------------------- actions -----
void AnalyticsPage::writeDaily() {
    int day = dayCombo_->currentIndex() + 1;
    string fileName;
    if (!writeDailyReport(day, fileName)) {
        reportResult_->setText(QString("Could not write the daily report for Day %1. Check that the working directory is writable.").arg(day));
        ctx_.toast("Could not write daily report.", "error");
        return;
    }
    reportResult_->setText(QString("Wrote %1 — Day %2 summary (event counts by type and severity, alerts raised that day, severity/rule totals, suppressed duplicates).")
                               .arg(Ui::qs(fileName), QString::number(day)));
    ctx_.toast(QString("Daily report saved to %1.").arg(Ui::qs(fileName)), "ok");
}

void AnalyticsPage::writeWeekly() {
    string fileName;
    if (!writeWeeklyReport(fileName)) {
        reportResult_->setText("Could not write the weekly report. Check that the working directory is writable.");
        ctx_.toast("Could not write weekly report.", "error");
        return;
    }
    reportResult_->setText(QString("Wrote %1 — weekly summary (severity/rule/status totals, average resolution time, top alert IPs, device volumes, hourly activity).")
                               .arg(Ui::qs(fileName)));
    ctx_.toast(QString("Weekly report saved to %1.").arg(Ui::qs(fileName)), "ok");
}

// --------------------------------------------------------------- refresh -----
void AnalyticsPage::refresh() {
    // ---- KPIs ---------------------------------------------------------------
    int sev[5];
    alertSeverityCounts(sev);
    int closed = 0;
    for (int i = 0; i < alertCount; i++)
        if ((alerts[i].status == ALERT_RESOLVED || alerts[i].status == ALERT_FALSE_POSITIVE) &&
            alerts[i].resolvedTime >= 0)
            closed++;

    eventsCard_->setValue(QString::number(eventCount));
    eventsCard_->setSubtitle(eventCount == 0 ? QStringLiteral("No events generated yet")
                                             : QString("%1 devices · %2 timestamps · %3-hour span")
                                                   .arg(deviceCount).arg(avlNodeCount())
                                                   .arg(eventCount > 0 ? (events[eventCount - 1].time / 60) : 0));

    alertsCard_->setValue(QString::number(alertCount));
    alertsCard_->setSubtitle(alertCount == 0 ? QStringLiteral("No detection run yet")
                                             : QString("%1 suppressed as duplicates").arg(suppressedAlertCount));

    int highRisk = sev[SEV_HIGH] + sev[SEV_CRITICAL];
    riskCard_->setValue(QString::number(highRisk));
    riskCard_->setSubtitle(QString("%1 Critical · %2 High · %3 Medium · %4 Low")
                               .arg(sev[SEV_CRITICAL]).arg(sev[SEV_HIGH]).arg(sev[SEV_MEDIUM]).arg(sev[SEV_LOW]));

    int avg = averageResolutionMinutes();
    if (avg < 0) {
        avgCard_->setValue(QStringLiteral("—"));
        avgCard_->setSubtitle(QStringLiteral("No closed alerts yet"));
    } else {
        avgCard_->setValue(QString("%1 min").arg(avg));
        avgCard_->setSubtitle(QString("%1 closed of %2 · simulated clock %3 min").arg(closed).arg(alertCount).arg(simNow));
    }

    // ---- hourly chart -------------------------------------------------------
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

    // ---- daily chart --------------------------------------------------------
    QStringList dayLabels;
    QVector<int> dayVals;
    for (int d = 1; d <= 7; d++) {
        dayLabels << QString("D%1").arg(d);
        int start = (d - 1) * MINUTES_PER_DAY;
        int end = start + MINUTES_PER_DAY - 1;
        int count = 0;
        for (int i = 0; i < eventCount; i++)
            if (events[i].time >= start && events[i].time <= end) count++;
        dayVals.append(count);
    }
    dailyChart_->setData(dayLabels, eventCount == 0 ? QVector<int>() : dayVals, Ui::Color::cyan(), BarChart::Vertical);

    // ---- alerts by rule -----------------------------------------------------
    QStringList ruleLabels;
    QVector<int> ruleVals;
    int rc[RULE_COUNT];
    alertRuleCounts(rc);
    for (int r = 0; r < RULE_COUNT; r++) {
        ruleLabels << QString("R%1").arg(r + 1);
        ruleVals.append(alertCount == 0 ? 0 : rc[r]);
    }
    ruleChart_->setData(ruleLabels, alertCount == 0 ? QVector<int>() : ruleVals, Ui::Color::amber(), BarChart::Vertical);

    // ---- alert status summary ----------------------------------------------
    int st[4] = {0, 0, 0, 0};
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].status >= 0 && alerts[i].status <= 3) st[alerts[i].status]++;
    statusSummary_->setText(alertCount == 0
                                ? QStringLiteral("No alerts yet")
                                : QString("%1 Open · %2 Investigating · %3 Resolved · %4 False Positive")
                                      .arg(st[ALERT_OPEN]).arg(st[ALERT_INVESTIGATING])
                                      .arg(st[ALERT_RESOLVED]).arg(st[ALERT_FALSE_POSITIVE]));

    // ---- top alert-generating IPs (max heap) --------------------------------
    topIpsTable_->setRowCount(0);
    if (alertCount > 0) {
        RankItem top[10];
        int n = topAlertIps(top, 10);
        int sum = 0;
        for (int i = 0; i < n; i++) sum += top[i].score;
        for (int i = 0; i < n; i++) {
            int r = topIpsTable_->rowCount();
            topIpsTable_->insertRow(r);
            topIpsTable_->setItem(r, 0, Ui::cell(QString("#%1").arg(i + 1), true, Qt::AlignCenter));
            topIpsTable_->setItem(r, 1, Ui::cell(Ui::qs(top[i].name), true));
            topIpsTable_->setItem(r, 2, Ui::cell(QString::number(top[i].score), true, Qt::AlignRight));
            double share = sum > 0 ? 100.0 * top[i].score / sum : 0.0;
            topIpsTable_->setItem(r, 3, Ui::cell(QString("%1%").arg(share, 0, 'f', 1), true, Qt::AlignRight));
        }
    }
    topIpsEmpty_->setVisible(alertCount == 0);

    // ---- device event volume (quick sort) -----------------------------------
    deviceTable_->setRowCount(0);
    if (eventCount > 0 && deviceCount > 0) {
        RankItem items[MAX_DEVICES];
        int n = rankDeviceVolumes(items);
        int total = 0;
        for (int i = 0; i < n; i++) total += items[i].score;
        for (int i = 0; i < n; i++) {
            int r = deviceTable_->rowCount();
            deviceTable_->insertRow(r);
            deviceTable_->setItem(r, 0, Ui::cell(QString("#%1").arg(i + 1), true, Qt::AlignCenter));
            QTableWidgetItem *name = Ui::cell(Ui::qs(items[i].name));
            if (i < 3 && items[i].score > 0) name->setForeground(Ui::Color::accent());
            deviceTable_->setItem(r, 1, name);
            deviceTable_->setItem(r, 2, Ui::cell(QString::number(items[i].score), true, Qt::AlignRight));
            double share = total > 0 ? 100.0 * items[i].score / total : 0.0;
            deviceTable_->setItem(r, 3, Ui::cell(QString("%1%").arg(share, 0, 'f', 1), true, Qt::AlignRight));
        }
    }
}
