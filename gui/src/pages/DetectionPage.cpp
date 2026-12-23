#include "DetectionPage.h"
#include "widgets/BarChart.h"
#include "widgets/KpiCard.h"

#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

DetectionPage::DetectionPage(const Ui::AppContext &ctx, QWidget *parent) : QWidget(parent), ctx_(ctx) {
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    // ---- KPI row -----------------------------------------------------------
    QHBoxLayout *kpis = new QHBoxLayout();
    kpis->setSpacing(14);
    alertsCard_ = new KpiCard("Alerts raised", "0", "No detection run yet", Ui::Color::accent());
    suppCard_ = new KpiCard("Duplicates suppressed", "0", "Same rule + source IP inside interval", Ui::Color::purple());
    riskCard_ = new KpiCard("High-risk alerts", "0", "High and Critical findings", Ui::Color::rose());
    queueCard_ = new KpiCard("Open in priority queue", "0", "Open alerts waiting for an analyst", Ui::Color::amber());
    kpis->addWidget(alertsCard_);
    kpis->addWidget(suppCard_);
    kpis->addWidget(riskCard_);
    kpis->addWidget(queueCard_);
    root->addLayout(kpis);

    // ---- body split --------------------------------------------------------
    QHBoxLayout *body = new QHBoxLayout();
    body->setSpacing(14);

    QVBoxLayout *left = new QVBoxLayout();
    left->setSpacing(12);

    // Rules panel.
    QFrame *rulesPanel = Ui::makePanel();
    QVBoxLayout *rulesLay = new QVBoxLayout(rulesPanel);
    rulesLay->setContentsMargins(14, 12, 14, 12);
    rulesLay->setSpacing(7);
    QHBoxLayout *rulesHead = new QHBoxLayout();
    rulesHead->addWidget(Ui::makeSectionTitle("Detection rules"));
    QLabel *rulesSub = Ui::makeMuted("Six transparent pattern rules · edit enable flags, thresholds and windows, then apply");
    rulesHead->addWidget(rulesSub);
    rulesHead->addStretch(1);
    QPushButton *applyBtn = Ui::makeGhostButton("Apply rule changes");
    QPushButton *defaultsBtn = Ui::makeDangerButton("Restore defaults");
    rulesHead->addWidget(applyBtn);
    rulesHead->addWidget(defaultsBtn);
    rulesLay->addLayout(rulesHead);
    QObject::connect(applyBtn, &QPushButton::clicked, this, [this] { applyRuleChanges(); });
    QObject::connect(defaultsBtn, &QPushButton::clicked, this, [this] { restoreDefaults(); });

    for (int r = 0; r < RULE_COUNT; r++) {
        QFrame *row = new QFrame();
        row->setStyleSheet("QFrame { background-color: #0a1424; border: 1px solid #172742; border-radius: 8px; }");
        QHBoxLayout *lay = new QHBoxLayout(row);
        lay->setContentsMargins(10, 6, 12, 6);
        lay->setSpacing(10);

        QCheckBox *check = new QCheckBox();
        check->setToolTip("Enable or disable this rule");
        check->setStyleSheet("QCheckBox::indicator { width: 16px; height: 16px; }");
        ruleW_[r].enabled = check;
        lay->addWidget(check);

        QVBoxLayout *texts = new QVBoxLayout();
        texts->setSpacing(1);
        QLabel *name = new QLabel(Ui::qs(rules[r].name));
        name->setStyleSheet("color: #edf5ff; font-size: 12px; font-weight: 600; background: transparent; border: none;");
        QLabel *desc = new QLabel(Ui::qs(rules[r].description));
        desc->setStyleSheet("color: #7f93b0; font-size: 10px; background: transparent; border: none;");
        desc->setWordWrap(true);
        texts->addWidget(name);
        texts->addWidget(desc);
        lay->addLayout(texts, 1);
        ruleW_[r].name = name;
        ruleW_[r].desc = desc;

        QLabel *badge = Ui::makeBadgeLabel(Ui::severityText(rules[r].severity), Ui::severityColor(rules[r].severity));
        badge->setStyleSheet(badge->styleSheet() + " border: none;");
        lay->addWidget(badge, 0, Qt::AlignVCenter);
        ruleW_[r].badge = badge;

        ruleW_[r].thresholdRule = rules[r].threshold > 0;
        if (ruleW_[r].thresholdRule) {
            QSpinBox *threshold = new QSpinBox();
            threshold->setRange(1, MAX_EVENTS);
            threshold->setValue(rules[r].threshold);
            threshold->setMaximumWidth(64);
            threshold->setToolTip("Minimum matching events from one source IP");
            QLabel *mid = new QLabel("events in");
            mid->setStyleSheet("color: #7f93b0; font-size: 10px; background: transparent; border: none;");
            QSpinBox *window = new QSpinBox();
            window->setRange(1, MINUTES_PER_WEEK);
            window->setValue(rules[r].window);
            window->setMaximumWidth(74);
            window->setToolTip("Sliding time window in simulated minutes");
            QLabel *unit = new QLabel("min");
            unit->setStyleSheet("color: #7f93b0; font-size: 10px; background: transparent; border: none;");
            lay->addWidget(threshold);
            lay->addWidget(mid);
            lay->addWidget(window);
            lay->addWidget(unit);
            ruleW_[r].threshold = threshold;
            ruleW_[r].window = window;
        } else {
            QLabel *single = new QLabel("single-event trigger");
            single->setStyleSheet("color: #6f88a8; font-size: 10px; font-style: italic; background: transparent; border: none;");
            lay->addWidget(single);
        }
        rulesLay->addWidget(row);
    }
    left->addWidget(rulesPanel);

    // Results panel.
    QFrame *resPanel = Ui::makePanel();
    QVBoxLayout *resLay = new QVBoxLayout(resPanel);
    resLay->setContentsMargins(14, 12, 14, 10);
    resLay->setSpacing(6);
    QHBoxLayout *resHead = new QHBoxLayout();
    resHead->addWidget(Ui::makeSectionTitle("Last detection run"));
    resHead->addStretch(1);
    runSummary_ = Ui::makeMuted("No detection run yet — press Run Detection.");
    runSummary_->setStyleSheet("color: #9fc4ea; font-size: 11px; font-weight: 600; background: transparent;");
    resHead->addWidget(runSummary_);
    resLay->addLayout(resHead);
    QHBoxLayout *resBody = new QHBoxLayout();
    resBody->setSpacing(14);
    severityChart_ = new BarChart();
    severityChart_->setMinimumWidth(240);
    severityChart_->setMinimumHeight(150);
    resBody->addWidget(severityChart_, 1);
    ruleResultTable_ = Ui::makeTable({"Rule", "Alerts"});
    ruleResultTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    ruleResultTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ruleResultTable_->verticalHeader()->setDefaultSectionSize(24);
    ruleResultTable_->setRowCount(RULE_COUNT);
    for (int r = 0; r < RULE_COUNT; r++) {
        ruleResultTable_->setItem(r, 0, Ui::cell(Ui::qs(rules[r].name)));
        ruleResultTable_->setItem(r, 1, Ui::cell("0", true, Qt::AlignCenter));
    }
    ruleResultTable_->setMaximumHeight(208);
    resBody->addWidget(ruleResultTable_, 1);
    resLay->addLayout(resBody);
    left->addWidget(resPanel);
    left->addStretch(1);
    body->addLayout(left, 1);

    // ---- right column ------------------------------------------------------
    QVBoxLayout *right = new QVBoxLayout();
    right->setSpacing(12);

    QFrame *indPanel = Ui::makePanel();
    QVBoxLayout *indLay = new QVBoxLayout(indPanel);
    indLay->setContentsMargins(14, 12, 14, 12);
    indLay->setSpacing(8);
    indLay->addWidget(Ui::makeSectionTitle("Suspicious indicators"));
    trieStats_ = Ui::makeMuted("suspiciousTrie · 0 keys");
    trieStats_->setStyleSheet("color: #8fb3d9; font-size: 11px; font-family: 'JetBrains Mono'; background: transparent;");
    indLay->addWidget(trieStats_);
    indicatorList_ = new QListWidget();
    indicatorList_->setMinimumHeight(104);
    indicatorList_->setMaximumHeight(140);
    indicatorList_->setFont(QFont(Ui::monoFamily(), 10));
    indLay->addWidget(indicatorList_);
    QHBoxLayout *addRow = new QHBoxLayout();
    addRow->setSpacing(6);
    indicatorEdit_ = new QLineEdit();
    indicatorEdit_->setPlaceholderText("IP or prefix, e.g. 10.9.9.9");
    QPushButton *addBtn = Ui::makeGhostButton("Add");
    addRow->addWidget(indicatorEdit_, 1);
    addRow->addWidget(addBtn);
    indLay->addLayout(addRow);
    QPushButton *removeBtn = Ui::makeDangerButton("Remove selected indicator");
    indLay->addWidget(removeBtn);
    QLabel *allowed = Ui::makeMuted("Allowed characters: digits, '.' and ':'. A stored prefix such as 198.51.100. matches every IP that begins with it. Duplicates and full lists are rejected.");
    allowed->setStyleSheet("color: #6f88a8; font-size: 10px; background: transparent;");
    indLay->addWidget(allowed);
    right->addWidget(indPanel);
    QObject::connect(addBtn, &QPushButton::clicked, this, [this] { addIndicator(); });
    QObject::connect(indicatorEdit_, &QLineEdit::returnPressed, this, [this] { addIndicator(); });
    QObject::connect(removeBtn, &QPushButton::clicked, this, [this] { removeIndicator(); });

    QFrame *suppPanel = Ui::makePanel();
    QVBoxLayout *suppLay = new QVBoxLayout(suppPanel);
    suppLay->setContentsMargins(14, 12, 14, 12);
    suppLay->setSpacing(8);
    suppLay->addWidget(Ui::makeSectionTitle("Duplicate suppression"));
    QLabel *suppNote = Ui::makeMuted("Alerts from the same rule and same source IP within this interval are counted as suppressed instead of created. 0 suppresses only same-minute duplicates.");
    suppLay->addWidget(suppNote);
    QHBoxLayout *intRow = new QHBoxLayout();
    QLabel *intLabel = new QLabel("Interval");
    intLabel->setStyleSheet("color: #9db3d1; font-size: 12px; background: transparent;");
    intervalSpin_ = new QSpinBox();
    intervalSpin_->setRange(0, MINUTES_PER_DAY);
    intervalSpin_->setValue(duplicateInterval);
    intervalSpin_->setSuffix(" minutes");
    intRow->addWidget(intLabel);
    intRow->addStretch(1);
    intRow->addWidget(intervalSpin_);
    suppLay->addLayout(intRow);
    QLabel *applyHint = Ui::makeMuted("Interval and rule edits take effect when you press Apply rule changes.");
    applyHint->setStyleSheet("color: #6f88a8; font-size: 10px; background: transparent;");
    suppLay->addWidget(applyHint);
    right->addWidget(suppPanel);

    QFrame *tipsPanel = Ui::makePanel();
    QVBoxLayout *tipsLay = new QVBoxLayout(tipsPanel);
    tipsLay->setContentsMargins(14, 12, 14, 12);
    tipsLay->setSpacing(6);
    tipsLay->addWidget(Ui::makeSectionTitle("Rule cheat sheet"));
    QLabel *tips = Ui::makeMuted(
        "R1 source IP matches indicator/prefix → High\n"
        "R2 failed logins ≥ threshold in window → High\n"
        "R3 connections ≥ threshold in window → Critical\n"
        "R4 telnet / rdp / sql service access → High\n"
        "R5 ws-* → db-server with sql → Medium\n"
        "R6 any events ≥ threshold in window → Low");
    tips->setStyleSheet("color: #9db3d1; font-size: 11px; background: transparent;");
    tipsLay->addWidget(tips);
    right->addWidget(tipsPanel);
    right->addStretch(1);

    QWidget *rightWrap = new QWidget();
    rightWrap->setFixedWidth(368);
    rightWrap->setLayout(right);
    right->setContentsMargins(0, 0, 0, 0);
    body->addWidget(rightWrap, 0);

    root->addLayout(body, 1);
}

// --------------------------------------------------------------- actions ----
void DetectionPage::applyRuleChanges() {
    bool changed = false;
    for (int r = 0; r < RULE_COUNT; r++) {
        bool en = ruleW_[r].enabled->isChecked();
        if (rules[r].enabled != en) {
            rules[r].enabled = en;
            changed = true;
        }
        if (ruleW_[r].thresholdRule && ruleW_[r].threshold && ruleW_[r].window) {
            int th = ruleW_[r].threshold->value();
            int win = ruleW_[r].window->value();
            if (th != rules[r].threshold || win != rules[r].window) {
                rules[r].threshold = th;
                rules[r].window = win;
                changed = true;
            }
        }
    }
    if (intervalSpin_->value() != duplicateInterval) {
        duplicateInterval = intervalSpin_->value();
        changed = true;
    }
    if (!changed) {
        ctx_.toast("No rule changes to apply.", "info");
        return;
    }
    ctx_.toast("Rule settings applied. Run Detection to evaluate the edited rules.", "ok");
    if (ctx_.refreshAll) ctx_.refreshAll();
}

void DetectionPage::addIndicator() {
    QString text = indicatorEdit_->text().trimmed();
    if (text.isEmpty()) {
        ctx_.toast("Enter an IP address or prefix first.", "warn");
        return;
    }
    if (addSuspiciousIndicator(text.toStdString()) >= 0) {
        indicatorEdit_->clear();
        ctx_.toast("Indicator added to the suspicious trie.", "ok");
        if (ctx_.refreshAll) ctx_.refreshAll();
    } else {
        ctx_.toast("Could not add indicator (duplicate, invalid character, or list full).", "warn");
    }
}

void DetectionPage::removeIndicator() {
    QListWidgetItem *item = indicatorList_->currentItem();
    if (!item) {
        ctx_.toast("Select an indicator to remove first.", "warn");
        return;
    }
    string ind = item->text().toStdString();
    if (removeSuspiciousIndicator(ind)) {
        ctx_.toast("Indicator removed and trie pruned.", "ok");
        if (ctx_.refreshAll) ctx_.refreshAll();
    } else {
        ctx_.toast("Indicator not found.", "warn");
    }
}

void DetectionPage::restoreDefaults() {
    QMessageBox::StandardButton answer = QMessageBox::question(
        this, "Restore defaults",
        "Restore the default six rules, thresholds, duplicate interval, indicators and analyst ring?\n\n"
        "All current alerts and investigation history will be cleared.");
    if (answer != QMessageBox::Yes) return;
    initDetection();
    ctx_.toast("Default rules, indicators and analyst ring restored; alerts cleared.", "ok");
    if (ctx_.refreshAll) ctx_.refreshAll();
}

void DetectionPage::updateSummary() {
    int sev[5];
    alertSeverityCounts(sev);
    int rc[RULE_COUNT];
    alertRuleCounts(rc);
    int closed = 0;
    for (int i = 0; i < alertCount; i++)
        if ((alerts[i].status == ALERT_RESOLVED || alerts[i].status == ALERT_FALSE_POSITIVE) &&
            alerts[i].resolvedTime >= 0)
            closed++;

    alertsCard_->setValue(QString::number(alertCount));
    alertsCard_->setSubtitle(alertCount == 0
                                 ? QStringLiteral("No detection run yet — press Run Detection")
                                 : QString("%1 open · %2 closed").arg(alertHeapSize()).arg(closed));
    suppCard_->setValue(QString::number(suppressedAlertCount));
    suppCard_->setSubtitle(QString("within %1 minute(s) · same rule + IP").arg(duplicateInterval));
    riskCard_->setValue(QString::number(sev[SEV_HIGH] + sev[SEV_CRITICAL]));
    riskCard_->setSubtitle(QString("%1 Critical · %2 High · %3 Medium")
                               .arg(sev[SEV_CRITICAL]).arg(sev[SEV_HIGH]).arg(sev[SEV_MEDIUM]));
    queueCard_->setValue(QString::number(alertHeapSize()));
    queueCard_->setSubtitle(QString("%1 total alerts in memory").arg(alertCount));

    if (alertCount == 0) {
        runSummary_->setText("No alerts yet — press Run Detection in the top bar.");
        severityChart_->setData({"Low", "Medium", "High", "Critical"}, QVector<int>(), Ui::Color::amber(), BarChart::Vertical);
    } else {
        runSummary_->setText(QString("%1 alerts created · %2 duplicates suppressed")
                                 .arg(alertCount).arg(suppressedAlertCount));
        QVector<int> vals;
        vals << sev[SEV_LOW] << sev[SEV_MEDIUM] << sev[SEV_HIGH] << sev[SEV_CRITICAL];
        severityChart_->setData({"Low", "Medium", "High", "Critical"}, vals, Ui::Color::amber(), BarChart::Vertical);
    }
    for (int r = 0; r < RULE_COUNT; r++) {
        if (QTableWidgetItem *it = ruleResultTable_->item(r, 1)) {
            it->setText(QString::number(rc[r]));
            it->setForeground(rc[r] > 0 ? Ui::Color::text() : Ui::Color::muted());
        }
        if (QTableWidgetItem *it = ruleResultTable_->item(r, 0)) {
            it->setText(Ui::qs(rules[r].name));
        }
    }
}

void DetectionPage::refresh() {
    for (int r = 0; r < RULE_COUNT; r++) {
        ruleW_[r].enabled->setChecked(rules[r].enabled);
        // Rule name/description/severity can change after loading rules.txt,
        // so keep the labels in sync with the live rule table.
        if (ruleW_[r].name) ruleW_[r].name->setText(Ui::qs(rules[r].name));
        if (ruleW_[r].desc) ruleW_[r].desc->setText(Ui::qs(rules[r].description));
        if (ruleW_[r].badge) ruleW_[r].badge->setText(Ui::severityText(rules[r].severity));
        if (ruleW_[r].thresholdRule && ruleW_[r].threshold && ruleW_[r].window) {
            ruleW_[r].threshold->setValue(rules[r].threshold);
            ruleW_[r].window->setValue(rules[r].window);
        }
    }
    intervalSpin_->setValue(duplicateInterval);

    indicatorList_->clear();
    for (int i = 0; i < suspiciousCount; i++)
        indicatorList_->addItem(Ui::qs(suspiciousList[i]));
    trieStats_->setText(QString("suspiciousTrie · %1 keys · %2 nodes")
                            .arg(trieKeyCount(suspiciousTrie)).arg(trieNodeCount(suspiciousTrie)));
    updateSummary();
}
