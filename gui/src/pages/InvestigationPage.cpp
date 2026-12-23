#include "InvestigationPage.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextCursor>
#include <QVBoxLayout>

InvestigationPage::InvestigationPage(const Ui::AppContext &ctx, QWidget *parent) : QWidget(parent), ctx_(ctx) {
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    tabs_ = new QTabWidget();
    tabs_->addTab(buildIpTab(), "IP Activity (hash table)");
    tabs_->addTab(buildTrieDeviceTab(), "Trie & Paths");
    tabs_->addTab(buildTimelineTab(), "Suspicious Timeline (AVL)");
    tabs_->addTab(buildReportsTab(), "Reports & Rankings");
    root->addWidget(tabs_, 1);
}

// ------------------------------------------------------------------ tab 1 ----
QWidget *InvestigationPage::buildIpTab() {
    QWidget *tab = new QWidget();
    QVBoxLayout *lay = new QVBoxLayout(tab);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->setSpacing(10);

    QHBoxLayout *row = new QHBoxLayout();
    row->setSpacing(8);
    row->addWidget(Ui::makeSectionTitle("Source IP"));
    ipEdit_ = new QLineEdit("203.0.113.66");
    ipEdit_->setMaximumWidth(210);
    ipEdit_->setFont(QFont(Ui::monoFamily(), 10));
    QPushButton *searchBtn = Ui::makePrimaryButton("Search IP (hash table)");
    row->addWidget(ipEdit_);
    row->addWidget(searchBtn);
    row->addSpacing(10);
    QLabel *quickLabel = Ui::makeMuted("Quick picks:");
    row->addWidget(quickLabel);
    const char *quickIps[] = {"203.0.113.66", "198.51.100.23", "192.0.2.77", "10.0.1.13"};
    for (const char *qip : quickIps) {
        QPushButton *chip = Ui::makeGhostButton(QString::fromLatin1(qip));
        chip->setFont(QFont(Ui::monoFamily(), 8));
        chip->setStyleSheet("padding: 5px 9px; font-size: 11px;");
        QString value = QString::fromLatin1(qip);
        QObject::connect(chip, &QPushButton::clicked, this, [this, value] {
            ipEdit_->setText(value);
            searchIp(value, true);
        });
        row->addWidget(chip);
    }
    row->addStretch(1);
    lay->addLayout(row);

    ipSummary_ = new QLabel("Enter an IP address and search. The hash table stores every event where the IP is source or destination.");
    ipSummary_->setStyleSheet("color: #9fc4ea; font-size: 12px; font-weight: 600; background: transparent;");
    lay->addWidget(ipSummary_);

    QHBoxLayout *split = new QHBoxLayout();
    split->setSpacing(12);
    QFrame *eventsPanel = Ui::makePanel();
    QVBoxLayout *evLay = new QVBoxLayout(eventsPanel);
    evLay->setContentsMargins(12, 10, 12, 12);
    evLay->setSpacing(6);
    evLay->addWidget(Ui::makeSectionTitle("Indexed event activity — chronological (oldest first)"));
    ipEventsTable_ = Ui::makeTable({"Time", "ID", "Type", "Severity", "Source IP", "Destination IP", "Service"});
    ipEventsTable_->verticalHeader()->setDefaultSectionSize(26);
    ipEventsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ipEventsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ipEventsTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    ipEventsTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    ipEventsTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    ipEventsTable_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    ipEventsTable_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    evLay->addWidget(ipEventsTable_, 1);
    split->addWidget(eventsPanel, 1);

    QFrame *alertsPanel = Ui::makePanel();
    alertsPanel->setMinimumWidth(350);
    alertsPanel->setMaximumWidth(400);
    QVBoxLayout *alLay = new QVBoxLayout(alertsPanel);
    alLay->setContentsMargins(12, 10, 12, 12);
    alLay->setSpacing(6);
    ipAlertsTitle_ = Ui::makeSectionTitle("Alerts linked to this IP");
    alLay->addWidget(ipAlertsTitle_);
    ipAlertsTable_ = Ui::makeTable({"#", "Severity", "Rule", "Status", "Analyst"});
    ipAlertsTable_->verticalHeader()->setDefaultSectionSize(28);
    ipAlertsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ipAlertsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ipAlertsTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    ipAlertsTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    ipAlertsTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    alLay->addWidget(ipAlertsTable_, 1);
    split->addWidget(alertsPanel, 0);
    lay->addLayout(split, 1);

    QObject::connect(searchBtn, &QPushButton::clicked, this, [this] { searchIp(ipEdit_->text().trimmed(), true); });
    QObject::connect(ipEdit_, &QLineEdit::returnPressed, this, [this] { searchIp(ipEdit_->text().trimmed(), true); });
    return tab;
}

// ------------------------------------------------------------------ tab 2 ----
QWidget *InvestigationPage::buildTrieDeviceTab() {
    QWidget *tab = new QWidget();
    QHBoxLayout *lay = new QHBoxLayout(tab);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->setSpacing(12);

    // Prefix search panel.
    QFrame *triePanel = Ui::makePanel();
    QVBoxLayout *tLay = new QVBoxLayout(triePanel);
    tLay->setContentsMargins(14, 12, 14, 12);
    tLay->setSpacing(8);
    tLay->addWidget(Ui::makeSectionTitle("Prefix search over observed IPs (trie)"));
    trieStats_ = new QLabel("Observed-IP trie: empty");
    trieStats_->setStyleSheet("color: #8fb3d9; font-size: 11px; font-family: 'JetBrains Mono'; background: transparent;");
    tLay->addWidget(trieStats_);
    QHBoxLayout *pRow = new QHBoxLayout();
    pRow->setSpacing(6);
    prefixEdit_ = new QLineEdit("10.0.1.");
    prefixEdit_->setFont(QFont(Ui::monoFamily(), 10));
    prefixEdit_->setPlaceholderText("e.g. 10.0.1. or 198.51.100.");
    QPushButton *prefixBtn = Ui::makePrimaryButton("Search prefix");
    pRow->addWidget(prefixEdit_, 1);
    pRow->addWidget(prefixBtn);
    tLay->addLayout(pRow);
    QHBoxLayout *chips = new QHBoxLayout();
    chips->setSpacing(6);
    const char *prefixes[] = {"10.0.1.", "10.0.2.", "198.51.100.", "203.0.113."};
    for (const char *p : prefixes) {
        QPushButton *chip = Ui::makeGhostButton(QString::fromLatin1(p));
        chip->setFont(QFont(Ui::monoFamily(), 8));
        chip->setStyleSheet("padding: 4px 8px; font-size: 10px;");
        QString value = QString::fromLatin1(p);
        QObject::connect(chip, &QPushButton::clicked, this, [this, value] {
            prefixEdit_->setText(value);
            searchPrefix(value, true);
        });
        chips->addWidget(chip);
    }
    chips->addStretch(1);
    tLay->addLayout(chips);
    prefixSummary_ = Ui::makeMuted("Enter a prefix to list every observed IP that starts with it.");
    prefixSummary_->setStyleSheet("color: #9fc4ea; font-size: 11px; font-weight: 600; background: transparent;");
    tLay->addWidget(prefixSummary_);
    prefixList_ = new QListWidget();
    prefixList_->setFont(QFont(Ui::monoFamily(), 9));
    tLay->addWidget(prefixList_, 1);
    QLabel *note = Ui::makeMuted("Each match shows its indexed event count and alert count from the hash table. The trie stores every IP seen in processed events (source and destination).");
    note->setStyleSheet("color: #6f88a8; font-size: 10px; background: transparent;");
    tLay->addWidget(note);
    lay->addWidget(triePanel, 1);
    QObject::connect(prefixBtn, &QPushButton::clicked, this, [this] { searchPrefix(prefixEdit_->text().trimmed(), true); });
    QObject::connect(prefixEdit_, &QLineEdit::returnPressed, this, [this] { searchPrefix(prefixEdit_->text().trimmed(), true); });

    // Device tools panel.
    QFrame *devPanel = Ui::makePanel();
    QVBoxLayout *dLay = new QVBoxLayout(devPanel);
    dLay->setContentsMargins(14, 12, 14, 12);
    dLay->setSpacing(8);
    dLay->addWidget(Ui::makeSectionTitle("Adjacency list & path trace"));

    QGridLayout *form = new QGridLayout();
    form->setHorizontalSpacing(8);
    form->setVerticalSpacing(8);
    neighborCombo_ = new QComboBox();
    QPushButton *neighborBtn = Ui::makeGhostButton("Show neighbors");
    pathFromCombo_ = new QComboBox();
    pathToCombo_ = new QComboBox();
    QPushButton *pathBtn = Ui::makePrimaryButton("Trace path (Dijkstra)");
    form->addWidget(Ui::makeMuted("Device"), 0, 0);
    form->addWidget(neighborCombo_, 0, 1);
    form->addWidget(neighborBtn, 0, 2);
    form->addWidget(Ui::makeMuted("From"), 1, 0);
    form->addWidget(pathFromCombo_, 1, 1);
    form->addWidget(Ui::makeMuted("To"), 1, 2, Qt::AlignRight | Qt::AlignVCenter);
    form->addWidget(pathToCombo_, 1, 3);
    form->addWidget(pathBtn, 1, 4);
    form->setColumnStretch(1, 1);
    form->setColumnStretch(2, 0);
    dLay->addLayout(form);

    deviceOutput_ = new QPlainTextEdit();
    deviceOutput_->setReadOnly(true);
    deviceOutput_->setFont(QFont(Ui::monoFamily(), 9));
    deviceOutput_->setPlaceholderText("Neighbors from the adjacency list and Dijkstra paths appear here.\nOffline devices and cut links are skipped by the traversals.");
    dLay->addWidget(deviceOutput_, 1);
    lay->addWidget(devPanel, 1);

    QObject::connect(neighborBtn, &QPushButton::clicked, this, [this] { showNeighbors(); });
    QObject::connect(pathBtn, &QPushButton::clicked, this, [this] { tracePath(); });
    return tab;
}

// ------------------------------------------------------------------ tab 3 ----
QWidget *InvestigationPage::buildTimelineTab() {
    QWidget *tab = new QWidget();
    QVBoxLayout *lay = new QVBoxLayout(tab);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->setSpacing(10);
    QHBoxLayout *head = new QHBoxLayout();
    QPushButton *loadBtn = Ui::makePrimaryButton("Load suspicious timeline (AVL in-order)");
    timelineSummary_ = Ui::makeMuted("Events whose source IP matches a suspicious indicator or whose service is telnet / rdp / sql, returned by an in-order AVL range query over all distinct timestamps.");
    head->addWidget(loadBtn);
    head->addWidget(timelineSummary_, 1);
    lay->addLayout(head);
    timelineTable_ = Ui::makeTable({"Time", "ID", "Type", "Severity", "Source IP", "Destination IP", "Service"});
    timelineTable_->verticalHeader()->setDefaultSectionSize(26);
    timelineTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    timelineTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    timelineTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    timelineTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    timelineTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    timelineTable_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    timelineTable_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    lay->addWidget(timelineTable_, 1);
    QObject::connect(loadBtn, &QPushButton::clicked, this, [this] { loadTimeline(true); });
    return tab;
}

// ------------------------------------------------------------------ tab 4 ----
QWidget *InvestigationPage::buildReportsTab() {
    QWidget *tab = new QWidget();
    QHBoxLayout *lay = new QHBoxLayout(tab);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->setSpacing(12);

    QFrame *rankPanel = Ui::makePanel();
    QVBoxLayout *rLay = new QVBoxLayout(rankPanel);
    rLay->setContentsMargins(14, 12, 14, 12);
    rLay->setSpacing(8);
    QHBoxLayout *rHead = new QHBoxLayout();
    rHead->addWidget(Ui::makeSectionTitle("Device event volume (quick sort)"));
    rHead->addStretch(1);
    QPushButton *reloadBtn = Ui::makeGhostButton("Recalculate");
    rHead->addWidget(reloadBtn);
    rLay->addLayout(rHead);
    volumeSummary_ = Ui::makeMuted("Counts events where each device is source or destination, then ranks with recursive quick sort (score descending, name ascending).");
    rLay->addWidget(volumeSummary_);
    volumeTable_ = Ui::makeTable({"Rank", "Device", "Events", "Share"});
    volumeTable_->verticalHeader()->setDefaultSectionSize(28);
    volumeTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    volumeTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    volumeTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    volumeTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    rLay->addWidget(volumeTable_, 1);
    lay->addWidget(rankPanel, 3);
    QObject::connect(reloadBtn, &QPushButton::clicked, this, [this] { loadVolumes(); });

    QFrame *reportPanel = Ui::makePanel();
    reportPanel->setMinimumWidth(360);
    reportPanel->setMaximumWidth(420);
    QVBoxLayout *pLay = new QVBoxLayout(reportPanel);
    pLay->setContentsMargins(14, 12, 14, 12);
    pLay->setSpacing(9);
    pLay->addWidget(Ui::makeSectionTitle("Incident investigation report"));
    QLabel *desc = Ui::makeMuted("Generates a text report for a source IP containing the suspicious-trie verdict, linked alerts, first/last seen timestamps and the full chronological event history. The file is written to the working directory as incident_<ip>.txt.");
    pLay->addWidget(desc);
    QHBoxLayout *ipRow = new QHBoxLayout();
    ipRow->setSpacing(6);
    reportIpEdit_ = new QLineEdit("203.0.113.66");
    reportIpEdit_->setFont(QFont(Ui::monoFamily(), 10));
    QPushButton *genBtn = Ui::makePrimaryButton("Generate report");
    ipRow->addWidget(reportIpEdit_, 1);
    ipRow->addWidget(genBtn);
    pLay->addLayout(ipRow);
    reportResult_ = new QLabel("No report generated in this session.");
    reportResult_->setWordWrap(true);
    reportResult_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    reportResult_->setStyleSheet("color: #9fc4ea; font-family: 'JetBrains Mono'; font-size: 11px; "
                                 "background: #0a1424; border: 1px solid #172742; border-radius: 8px; padding: 10px;");
    pLay->addWidget(reportResult_);
    pLay->addStretch(1);
    lay->addWidget(reportPanel, 2);
    QObject::connect(genBtn, &QPushButton::clicked, this, [this] { generateReport(); });
    QObject::connect(reportIpEdit_, &QLineEdit::returnPressed, this, [this] { generateReport(); });
    return tab;
}

// ---------------------------------------------------------------- helpers ----
void InvestigationPage::fillEventTable(QTableWidget *table, const QVector<int> &rows) {
    table->setRowCount(rows.size());
    for (int r = 0; r < rows.size(); r++) {
        int ei = rows[r];
        if (ei < 0 || ei >= eventCount) continue;
        const Event &e = events[ei];
        table->setItem(r, 0, Ui::cell(Ui::formatTime(e.time), true));
        table->setItem(r, 1, Ui::cell(QString::number(e.id), true));
        table->setItem(r, 2, Ui::cell(Ui::eventTypeLabel(e.type)));
        QTableWidgetItem *sev = Ui::cell(Ui::severityText(e.severity));
        Ui::styleSeverityCell(sev, e.severity);
        table->setItem(r, 3, sev);
        table->setItem(r, 4, Ui::cell(Ui::qs(e.srcIp), true));
        table->setItem(r, 5, Ui::cell(Ui::qs(e.dstIp), true));
        table->setItem(r, 6, Ui::cell(e.service.empty() ? QStringLiteral("—") : Ui::qs(e.service), true));
    }
    table->scrollToTop();
}

void InvestigationPage::fillAlertTable(const QString &ip) {
    ipAlertsTable_->setRowCount(0);
    int linked = 0;
    for (int i = 0; i < alertCount; i++) {
        const Alert &a = alerts[i];
        if (Ui::qs(a.srcIp) != ip) continue;
        int r = ipAlertsTable_->rowCount();
        ipAlertsTable_->insertRow(r);
        ipAlertsTable_->setItem(r, 0, Ui::cell(QString("#%1").arg(a.id), true));
        QTableWidgetItem *sev = Ui::cell(Ui::severityText(a.severity));
        Ui::styleSeverityCell(sev, a.severity);
        ipAlertsTable_->setItem(r, 1, sev);
        // Compact rule code keeps this side panel readable; the full name is
        // available as a tooltip (and on the Alerts page).
        QTableWidgetItem *ruleCell = Ui::cell(QString("R%1").arg(a.ruleId), true);
        ruleCell->setToolTip(Ui::ruleName(a.ruleId));
        ipAlertsTable_->setItem(r, 2, ruleCell);
        QTableWidgetItem *st = Ui::cell(Ui::alertStatusText(a.status));
        Ui::styleStatusCell(st, a.status);
        ipAlertsTable_->setItem(r, 3, st);
        ipAlertsTable_->setItem(r, 4, Ui::cell(Ui::analystLabel(a.analyst)));
        linked++;
    }
    ipAlertsTitle_->setText(QString("Alerts linked to this IP (%1)").arg(linked));
}

void InvestigationPage::fillCombos() {
    auto refill = [](QComboBox *combo, const QString &preferred) {
        QString old = combo->currentText();
        if (old.isEmpty()) old = preferred;
        combo->clear();
        for (int i = 0; i < deviceCount; i++) combo->addItem(Ui::qs(devices[i].id));
        int idx = combo->findText(old);
        if (idx < 0) idx = combo->findText(preferred);
        if (idx < 0 && combo->count() > 0) idx = 0;
        if (idx >= 0) combo->setCurrentIndex(idx);
    };
    refill(neighborCombo_, "ws-04");
    refill(pathFromCombo_, "ws-04");
    refill(pathToCombo_, "web-server");
}

void InvestigationPage::searchIp(const QString &ip, bool announce) {
    if (ip.isEmpty()) {
        if (announce) ctx_.toast("Enter an IP address first.", "warn");
        return;
    }
    if (eventCount == 0) {
        ipSummary_->setText("No events yet. Generate events first.");
        ipEventsTable_->setRowCount(0);
        ipAlertsTable_->setRowCount(0);
        hasSearchedIp_ = false;
        if (announce) ctx_.toast("No events yet. Generate events first.", "warn");
        return;
    }
    if (hashEntryCount == 0) {
        ipSummary_->setText("No events indexed yet. Process the incoming event queue first.");
        ipEventsTable_->setRowCount(0);
        ipAlertsTable_->setRowCount(0);
        hasSearchedIp_ = false;
        if (announce) ctx_.toast("No events indexed yet — process the incoming event queue first.", "warn");
        return;
    }
    hasSearchedIp_ = true;
    lastIp_ = ip;
    ipEdit_->setText(ip);
    HashEntry *entry = hashFind(ip.toStdString());
    if (!entry) {
        ipSummary_->setText(QString("No indexed activity for %1. The hash table contains no entry for this IP.").arg(ip));
        ipEventsTable_->setRowCount(0);
        ipAlertsTitle_->setText("Alerts linked to this IP (0)");
        ipAlertsTable_->setRowCount(0);
        if (announce) ctx_.toast(QString("No indexed activity for %1.").arg(ip), "info");
        return;
    }
    int idx[MAX_EVENTS];
    int n = collectEventsForIp(ip.toStdString(), idx);
    QVector<int> rows;
    rows.reserve(n);
    for (int i = 0; i < n; i++) rows.append(idx[i]);
    fillEventTable(ipEventsTable_, rows);
    fillAlertTable(ip);
    ipSummary_->setText(QString("%1 indexed events  ·  %2 alerts linked  ·  suspicious source: %3  ·  trie prefix match: %4")
                            .arg(n).arg(entry->alertCount)
                            .arg(QString(isSuspiciousSource(ip.toStdString()) ? "YES" : "no"),
                                 QString(trieContainsPrefix(suspiciousTrie, ip.toStdString()) ? "yes" : "no")));
    if (announce) ctx_.toast(QString("Hash lookup for %1: %2 events, %3 linked alerts.").arg(ip).arg(n).arg(entry->alertCount), "ok");
}

void InvestigationPage::searchPrefix(const QString &prefix, bool announce) {
    if (prefix.isEmpty()) {
        if (announce) ctx_.toast("Enter an IP prefix (for example 10.0.1.).", "warn");
        return;
    }
    if (ipTrie == NULL || trieKeyCount(ipTrie) == 0) {
        prefixSummary_->setText("Observed-IP trie is empty. Generate events and process the incoming queue first.");
        prefixList_->clear();
        hasSearchedPrefix_ = false;
        if (announce) ctx_.toast("Observed-IP trie is empty — process events first.", "warn");
        return;
    }
    hasSearchedPrefix_ = true;
    lastPrefix_ = prefix;
    prefixEdit_->setText(prefix);
    string out[128];
    int n = triePrefixSearch(ipTrie, prefix.toStdString(), out, 128);
    prefixList_->clear();
    if (n == 0) {
        prefixSummary_->setText(QString("No observed IP starts with '%1'.").arg(prefix));
        if (announce) ctx_.toast(QString("No observed IP starts with '%1'.").arg(prefix), "info");
        return;
    }
    prefixSummary_->setText(QString("Prefix '%1' matched %2 observed IP address(es) in the trie:").arg(prefix).arg(n));
    for (int i = 0; i < n; i++) {
        QString ip = Ui::qs(out[i]);
        int evCount = hashEventCount(out[i]);
        HashEntry *e = hashFind(out[i]);
        int alertsLinked = e ? e->alertCount : 0;
        QString line = QString("%1   events %2   alerts %3").arg(ip, -16).arg(evCount, -5).arg(alertsLinked);
        if (isSuspiciousSource(out[i])) line += "   [indicator match]";
        prefixList_->addItem(line);
    }
    if (announce) ctx_.toast(QString("Trie prefix search matched %1 IP address(es).").arg(n), "ok");
}

void InvestigationPage::showNeighbors() {
    int idx = findDevice(neighborCombo_->currentText().toStdString());
    if (idx < 0) {
        deviceOutput_->setPlainText("Device not found.");
        return;
    }
    const Device &d = devices[idx];
    QStringList lines;
    lines << QString("Devices linked to %1 (adjacency list):").arg(Ui::qs(d.id));
    lines << QString("  %1 · %2 · %3 · %4").arg(Ui::qs(d.id), Ui::deviceTypeText(d.type), Ui::qs(d.ip),
                                                 QString(d.online ? "ONLINE" : "OFFLINE"));
    lines << "";
    int links = 0;
    for (AdjNode *n = d.head; n; n = n->next) {
        const Device &other = devices[n->to];
        lines << QString("  %1 %2  %3 ms link %4, neighbor %5")
                     .arg(Ui::qs(other.id), -16).arg(Ui::deviceTypeText(other.type), -12)
                     .arg(n->latency).arg(QString(n->active ? "UP" : "CUT"),
                                          QString(other.online ? "ONLINE" : "OFFLINE"));
        links++;
    }
    if (links == 0) lines << "  (no links)";
    int involved = 0;
    for (int i = 0; i < eventCount; i++)
        if (Ui::qs(events[i].srcDevice) == Ui::qs(d.id) || Ui::qs(events[i].dstDevice) == Ui::qs(d.id)) involved++;
    lines << "";
    lines << QString("Events where this device is source or destination: %1").arg(involved);
    deviceOutput_->setPlainText(lines.join("\n"));
}

void InvestigationPage::tracePath() {
    QString from = pathFromCombo_->currentText();
    QString to = pathToCombo_->currentText();
    int src = findDevice(from.toStdString());
    int dst = findDevice(to.toStdString());
    if (src < 0 || dst < 0) {
        deviceOutput_->setPlainText("Device not found.");
        return;
    }
    int dist[MAX_DEVICES], parent[MAX_DEVICES], order[MAX_DEVICES];
    int n = graphDijkstra(src, dist, parent, order);
    if (n == 0) {
        deviceOutput_->setPlainText(QString("Source device %1 is offline; no path can start there.").arg(from));
        return;
    }
    QStringList lines;
    lines << QString("Dijkstra from %1 — settled nodes:").arg(from);
    for (int i = 0; i < n; i++) {
        int v = order[i];
        lines << QString("  %1 %2").arg(Ui::qs(devices[v].id), -16)
                     .arg(dist[v] == -1 ? QStringLiteral("-") : QString("%1 ms").arg(dist[v]));
    }
    lines << "";
    if (dist[dst] == -1) {
        lines << QString("No active path from %1 to %2.").arg(from, to);
        if (ctx_.toast) ctx_.toast(QString("No active path from %1 to %2.").arg(from, to), "warn");
    } else {
        QString path = Ui::qs(buildPath(src, dst, parent));
        lines << QString("Path: %1 (%2 ms)").arg(path).arg(dist[dst]);
    }
    deviceOutput_->setPlainText(lines.join("\n"));
}

void InvestigationPage::loadTimeline(bool announce) {
    if (!avlRoot) {
        timelineSummary_->setText("AVL tree is empty. Generate events and process the queue first.");
        timelineTable_->setRowCount(0);
        timelineLoaded_ = false;
        if (announce) ctx_.toast("AVL tree is empty — process events first.", "warn");
        return;
    }
    timelineLoaded_ = true;
    int tl[MAX_EVENTS];
    int n = collectSuspiciousTimeline(tl);
    QVector<int> rows;
    rows.reserve(n);
    for (int i = 0; i < n; i++) rows.append(tl[i]);
    fillEventTable(timelineTable_, rows);
    timelineSummary_->setText(QString("%1 suspicious or restricted event(s) in chronological AVL in-order (source matches the indicator trie or service is telnet / rdp / sql).")
                                  .arg(n));
    if (announce) ctx_.toast(QString("Suspicious timeline loaded: %1 event(s).").arg(n), "info");
}

void InvestigationPage::loadVolumes() {
    RankItem items[MAX_DEVICES];
    int n = rankDeviceVolumes(items);
    volumesLoaded_ = true;
    volumeTable_->setRowCount(n);
    int total = 0;
    for (int i = 0; i < n; i++) total += items[i].score;
    for (int i = 0; i < n; i++) {
        volumeTable_->setItem(i, 0, Ui::cell(QString("#%1").arg(i + 1), true, Qt::AlignCenter));
        QTableWidgetItem *name = Ui::cell(Ui::qs(items[i].name));
        if (i < 3 && items[i].score > 0) name->setForeground(Ui::Color::accent());
        volumeTable_->setItem(i, 1, name);
        volumeTable_->setItem(i, 2, Ui::cell(QString::number(items[i].score), true, Qt::AlignRight));
        double share = total > 0 ? 100.0 * items[i].score / total : 0.0;
        volumeTable_->setItem(i, 3, Ui::cell(QString("%1%").arg(share, 0, 'f', 1), true, Qt::AlignRight));
    }
    volumeSummary_->setText(QString("%1 devices ranked by involved events (total device-event pairs: %2). Source or destination involvement counts once each.").arg(n).arg(total));
}

void InvestigationPage::generateReport() {
    QString ip = reportIpEdit_->text().trimmed();
    if (ip.isEmpty()) {
        ctx_.toast("Enter a source IP first.", "warn");
        return;
    }
    string fileName;
    bool ok = writeIncidentReport(ip.toStdString(), fileName);
    if (!ok) {
        reportResult_->setText(QString("Could not write the incident report for %1. Check that the working directory is writable.").arg(ip));
        ctx_.toast("Could not write incident report.", "error");
        return;
    }
    int idxArr[MAX_EVENTS];
    int n = collectEventsForIp(ip.toStdString(), idxArr);
    HashEntry *entry = hashFind(ip.toStdString());
    int alertsLinked = entry ? entry->alertCount : 0;
    QString name = Ui::qs(fileName);
    reportResult_->setText(QString("Saved %1\n%2 indexed events  ·  %3 linked alerts\nSuspicious source: %4\nWritten to the current working directory.")
                               .arg(name).arg(n).arg(alertsLinked)
                               .arg(isSuspiciousSource(ip.toStdString()) ? "yes (trie prefix/indicator)" : "no"));
    ctx_.toast(QString("Incident report saved to %1 (%2 events, %3 alerts linked).").arg(name).arg(n).arg(alertsLinked), "ok");
    if (ctx_.refreshAll) ctx_.refreshAll();
}

// ----------------------------------------------------------------- refresh ----
void InvestigationPage::refresh() {
    fillCombos();
    trieStats_->setText(ipTrie ? QString("Observed-IP trie: %1 keys · %2 nodes")
                                     .arg(trieKeyCount(ipTrie)).arg(trieNodeCount(ipTrie))
                               : QStringLiteral("Observed-IP trie: empty"));

    if (eventCount == 0) {
        hasSearchedIp_ = false;
        hasSearchedPrefix_ = false;
        timelineLoaded_ = false;
        volumesLoaded_ = false;
        autoRan_ = false;
        ipSummary_->setText("No events yet. Generate events and process the queue to populate the indexes.");
        ipEventsTable_->setRowCount(0);
        ipAlertsTable_->setRowCount(0);
        ipAlertsTitle_->setText("Alerts linked to this IP");
        prefixList_->clear();
        prefixSummary_->setText("Observed-IP trie is empty until events are processed.");
        timelineTable_->setRowCount(0);
        timelineSummary_->setText("No events yet — generate and process events first.");
        volumeTable_->setRowCount(0);
        volumeSummary_->setText("No device activity yet.");
    } else {
        if (!autoRan_ && hashEntryCount > 0) {
            autoRan_ = true;
            searchIp("203.0.113.66", false);
        } else if (hasSearchedIp_) {
            searchIp(lastIp_, false);
        }
        if (hasSearchedPrefix_) searchPrefix(lastPrefix_, false);
        if (hashEntryCount > 0 && avlRoot && !timelineLoaded_) {
            loadTimeline(false);
        } else if (timelineLoaded_ && avlRoot) {
            loadTimeline(false);
        }
        if (eventCount > 0 && !volumesLoaded_) loadVolumes();
        else if (volumesLoaded_) loadVolumes();
        if (eventCount > 0 && hashEntryCount == 0) {
            ipSummary_->setText("Events generated but not indexed yet. Press Process Queue to populate the hash table and AVL tree.");
        }
    }
}
