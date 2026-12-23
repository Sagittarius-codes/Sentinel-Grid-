#include "AlertsPage.h"
#include "widgets/IncidentCard.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

AlertsPage::AlertsPage(const Ui::AppContext &ctx, QWidget *parent) : QWidget(parent), ctx_(ctx) {
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    // ---- toolbar -----------------------------------------------------------
    QFrame *bar = Ui::makePanel();
    QHBoxLayout *barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(14, 9, 12, 9);
    barLay->setSpacing(8);
    barLay->addWidget(Ui::makeSectionTitle("Priority queue"));
    summaryLabel_ = Ui::makeMuted("No alerts yet — run detection first.");
    summaryLabel_->setStyleSheet("color: #9db3d1; font-size: 11px; background: transparent;");
    barLay->addWidget(summaryLabel_, 1);
    QPushButton *peekBtn = Ui::makeGhostButton("Peek Next");
    QPushButton *processBtn = Ui::makePrimaryButton("Process Next Alert");
    QPushButton *undoBtn = Ui::makeGhostButton("Undo Last");
    peekBtn->setToolTip("Show the highest-priority Open alert without removing it from the heap");
    processBtn->setToolTip("Pop the top Open alert, assign the next analyst round-robin and set it Investigating");
    undoBtn->setToolTip("Pop the most recent history entry and restore status, analyst and resolved time");
    barLay->addWidget(peekBtn);
    barLay->addWidget(processBtn);
    barLay->addWidget(undoBtn);
    root->addWidget(bar);
    QObject::connect(peekBtn, &QPushButton::clicked, this, [this] { peekNext(); });
    QObject::connect(processBtn, &QPushButton::clicked, this, [this] { processNext(); });
    QObject::connect(undoBtn, &QPushButton::clicked, this, [this] { undoLast(); });

    // ---- body --------------------------------------------------------------
    QHBoxLayout *body = new QHBoxLayout();
    body->setSpacing(14);

    QVBoxLayout *left = new QVBoxLayout();
    left->setSpacing(12);

    // Alerts table panel.
    QFrame *alertsPanel = Ui::makePanel();
    QVBoxLayout *alertsLay = new QVBoxLayout(alertsPanel);
    alertsLay->setContentsMargins(14, 12, 14, 12);
    alertsLay->setSpacing(8);
    QHBoxLayout *filterRow = new QHBoxLayout();
    filterRow->setSpacing(8);
    filterRow->addWidget(Ui::makeSectionTitle("Alerts"));
    filterRow->addSpacing(6);
    statusFilter_ = new QComboBox();
    statusFilter_->addItems({"Any status", "Open", "Investigating", "Resolved", "False Positive"});
    sevFilter_ = new QComboBox();
    sevFilter_->addItems({"Any severity", "Low", "Medium", "High", "Critical"});
    prioritySort_ = new QCheckBox("Priority order");
    prioritySort_->setChecked(true);
    prioritySort_->setToolTip("Insertion sort: severity high→low, then earlier event time, then lower alert ID");
    filterRow->addWidget(statusFilter_);
    filterRow->addWidget(sevFilter_);
    filterRow->addWidget(prioritySort_);
    filterRow->addStretch(1);
    alertsLay->addLayout(filterRow);

    table_ = Ui::makeTable({"#", "Severity", "Rule", "Source IP", "Event #", "Event time", "Status", "Analyst"});
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(7, QHeaderView::ResizeToContents);
    table_->verticalHeader()->setDefaultSectionSize(30);
    alertsLay->addWidget(table_, 1);
    QObject::connect(statusFilter_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                     [this](int) { fillTable(); });
    QObject::connect(sevFilter_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                     [this](int) { fillTable(); });
    QObject::connect(prioritySort_, &QCheckBox::toggled, this, [this](bool) { fillTable(); });
    QObject::connect(table_, &QTableWidget::itemSelectionChanged, this, [this] { onSelectionChanged(); });
    left->addWidget(alertsPanel, 1);

    // History panel.
    QFrame *histPanel = Ui::makePanel();
    QVBoxLayout *histLay = new QVBoxLayout(histPanel);
    histLay->setContentsMargins(14, 10, 14, 10);
    histLay->setSpacing(6);
    historyTitle_ = Ui::makeSectionTitle("Investigation history stack (0 entries)");
    histLay->addWidget(historyTitle_);
    historyList_ = new QListWidget();
    historyList_->setFont(QFont(Ui::monoFamily(), 8));
    historyList_->setWordWrap(true);
    historyList_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    historyList_->setMaximumHeight(140);
    historyList_->setMinimumHeight(84);
    histLay->addWidget(historyList_);
    left->addWidget(histPanel);
    body->addLayout(left, 1);

    // Right column.
    QVBoxLayout *right = new QVBoxLayout();
    right->setSpacing(12);
    card_ = new IncidentCard();
    right->addWidget(card_);

    QFrame *statusPanel = Ui::makePanel();
    QVBoxLayout *statusLay = new QVBoxLayout(statusPanel);
    statusLay->setContentsMargins(14, 11, 14, 12);
    statusLay->setSpacing(8);
    statusLay->addWidget(Ui::makeSectionTitle("Update selected alert"));
    QGridLayout *sgrid = new QGridLayout();
    sgrid->setHorizontalSpacing(8);
    sgrid->setVerticalSpacing(8);
    btnInvestigating_ = Ui::makeGhostButton("Set Investigating");
    btnResolved_ = Ui::makePrimaryButton("Resolve");
    btnFalsePositive_ = Ui::makeGhostButton("False Positive");
    btnReopen_ = Ui::makeGhostButton("Reopen (Open)");
    sgrid->addWidget(btnInvestigating_, 0, 0);
    sgrid->addWidget(btnResolved_, 0, 1);
    sgrid->addWidget(btnFalsePositive_, 1, 0);
    sgrid->addWidget(btnReopen_, 1, 1);
    statusLay->addLayout(sgrid);
    QLabel *hint = Ui::makeMuted("Closing an alert advances the simulated analyst clock by 15 minutes and stores resolvedTime. Every accepted update pushes a history entry.");
    hint->setStyleSheet("color: #6f88a8; font-size: 10px; background: transparent;");
    statusLay->addWidget(hint);
    right->addWidget(statusPanel);
    QObject::connect(btnInvestigating_, &QPushButton::clicked, this, [this] { changeStatus(ALERT_INVESTIGATING); });
    QObject::connect(btnResolved_, &QPushButton::clicked, this, [this] { changeStatus(ALERT_RESOLVED); });
    QObject::connect(btnFalsePositive_, &QPushButton::clicked, this, [this] { changeStatus(ALERT_FALSE_POSITIVE); });
    QObject::connect(btnReopen_, &QPushButton::clicked, this, [this] { changeStatus(ALERT_OPEN); });

    QFrame *escPanel = Ui::makePanel();
    QVBoxLayout *escLay = new QVBoxLayout(escPanel);
    escLay->setContentsMargins(14, 11, 14, 12);
    escLay->setSpacing(7);
    escLay->addWidget(Ui::makeSectionTitle("Escalation watch"));
    escalationSummary_ = Ui::makeMuted("No unresolved alerts.");
    escLay->addWidget(escalationSummary_);
    QPushButton *escBtn = Ui::makeGhostButton("View escalation notifications");
    escLay->addWidget(escBtn);
    right->addWidget(escPanel);
    right->addStretch(1);
    QObject::connect(escBtn, &QPushButton::clicked, this, [this] { showEscalations(); });

    QWidget *rightWrap = new QWidget();
    rightWrap->setFixedWidth(366);
    rightWrap->setLayout(right);
    right->setContentsMargins(0, 0, 0, 0);
    body->addWidget(rightWrap, 0);
    root->addLayout(body, 1);

    updateHeader();
    updateCard();
}

// ---------------------------------------------------------------- helpers ----
int AlertsPage::selectedAlertIndex() const {
    if (selectedAlertId_ <= 0) return -1;
    return alertIndexById(selectedAlertId_);
}

void AlertsPage::onSelectionChanged() {
    int row = table_->currentRow();
    if (row < 0 || row >= rowToAlert_.size()) return;
    int idx = rowToAlert_[row];
    if (idx < 0 || idx >= alertCount) return;
    selectedAlertId_ = alerts[idx].id;
    updateCard();
}

void AlertsPage::updateCard() {
    int idx = selectedAlertIndex();
    if (idx < 0) {
        card_->clear("Process the priority queue or select an alert to inspect it.");
    } else {
        card_->setAlert(idx);
    }
    bool has = idx >= 0;
    btnInvestigating_->setEnabled(has);
    btnResolved_->setEnabled(has);
    btnFalsePositive_->setEnabled(has);
    btnReopen_->setEnabled(has);
}

void AlertsPage::selectAlertRow(int alertId) {
    for (int r = 0; r < rowToAlert_.size(); r++) {
        int idx = rowToAlert_[r];
        if (idx >= 0 && idx < alertCount && alerts[idx].id == alertId) {
            QSignalBlocker blocker(table_);
            table_->selectRow(r);
            table_->scrollToItem(table_->item(r, 0));
            selectedAlertId_ = alertId;
            updateCard();
            return;
        }
    }
}

void AlertsPage::fillTable() {
    int wantStatus = statusFilter_->currentIndex() - 1;   // -1 = any
    int wantSev = sevFilter_->currentIndex();             // 0 = any, 1..4
    int order[MAX_ALERTS];
    int n = 0;
    if (prioritySort_->isChecked()) {
        n = sortedAlertsBySeverity(order);
    } else {
        n = alertCount;
        for (int i = 0; i < n; i++) order[i] = i;
    }
    QVector<int> rows;
    for (int k = 0; k < n; k++) {
        int idx = order[k];
        if (idx < 0 || idx >= alertCount) continue;
        const Alert &a = alerts[idx];
        if (wantStatus >= 0 && a.status != wantStatus) continue;
        if (wantSev >= 1 && a.severity != wantSev) continue;
        rows.append(idx);
    }

    {
        QSignalBlocker blocker(table_);
        table_->setRowCount(0);
        rowToAlert_ = rows;
        table_->setRowCount(rows.size());
        for (int r = 0; r < rows.size(); r++) {
            const Alert &a = alerts[rows[r]];
            table_->setItem(r, 0, Ui::cell(QString("#%1").arg(a.id), true));
            QTableWidgetItem *sev = Ui::cell(Ui::severityText(a.severity));
            Ui::styleSeverityCell(sev, a.severity);
            table_->setItem(r, 1, sev);
            table_->setItem(r, 2, Ui::cell(Ui::ruleName(a.ruleId)));
            table_->setItem(r, 3, Ui::cell(Ui::qs(a.srcIp), true));
            table_->setItem(r, 4, Ui::cell(QString::number(a.eventId), true));
            table_->setItem(r, 5, Ui::cell(Ui::formatTime(a.time), true));
            QTableWidgetItem *st = Ui::cell(Ui::alertStatusText(a.status));
            Ui::styleStatusCell(st, a.status);
            table_->setItem(r, 6, st);
            table_->setItem(r, 7, Ui::cell(Ui::analystLabel(a.analyst)));
        }
    }

    int targetRow = -1;
    for (int r = 0; r < rows.size(); r++)
        if (alerts[rows[r]].id == selectedAlertId_) { targetRow = r; break; }
    if (targetRow < 0 && !rows.isEmpty()) {
        targetRow = 0;
        selectedAlertId_ = alerts[rows[0]].id;
    }
    if (targetRow < 0) selectedAlertId_ = -1;

    if (targetRow >= 0) {
        QSignalBlocker blocker(table_);
        table_->selectRow(targetRow);
    }
    updateCard();
}

void AlertsPage::updateHeader() {
    int st[4] = {0, 0, 0, 0};
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].status >= 0 && alerts[i].status <= 3) st[alerts[i].status]++;
    if (alertCount == 0) {
        summaryLabel_->setText("No alerts yet — run detection first.");
    } else {
        summaryLabel_->setText(QString("%1 alerts · %2 open in PQ · %3 investigating · %4 closed · simulated clock %5 min")
                                   .arg(alertCount).arg(alertHeapSize()).arg(st[ALERT_INVESTIGATING])
                                   .arg(st[ALERT_RESOLVED] + st[ALERT_FALSE_POSITIVE]).arg(simNow));
    }

    int unresolved = 0, notify = 0;
    for (int i = 0; i < alertCount; i++) {
        const Alert &a = alerts[i];
        if (a.status == ALERT_OPEN || a.status == ALERT_INVESTIGATING) {
            unresolved++;
            if (a.severity == SEV_HIGH || a.severity == SEV_CRITICAL) notify++;
        }
    }
    escalationSummary_->setText(unresolved == 0
                                    ? QStringLiteral("No unresolved alerts — everything is closed.")
                                    : QString("%1 unresolved alert(s) · %2 escalation notification(s) for unresolved High/Critical alerts")
                                          .arg(unresolved).arg(notify));
}

void AlertsPage::updateHistory() {
    historyList_->clear();
    historyTitle_->setText(QString("Investigation history stack (%1 entries, top first)").arg(historyCount));
    int i = 0;
    for (HistoryNode *h = historyTop; h; h = h->next, i++) {
        QString line = QString("[%1] %2  |  alert #%3  |  %4 -> %5  |  analyst %6 -> %7")
                           .arg(i).arg(Ui::qs(h->action)).arg(h->alertId)
                           .arg(Ui::alertStatusText(h->oldStatus), Ui::alertStatusText(h->newStatus),
                                Ui::analystLabel(h->oldAnalyst), Ui::analystLabel(h->newAnalyst));
        if (h->oldResolvedTime != h->newResolvedTime)
            line += QString("  |  resolvedTime %1 -> %2").arg(h->oldResolvedTime).arg(h->newResolvedTime);
        line += QString("  |  t=%1 min").arg(h->time);
        historyList_->addItem(line);
    }
    if (historyCount == 0)
        historyList_->addItem("(empty) — process an alert or update a status to push an entry.");
}

// ---------------------------------------------------------------- actions ----
void AlertsPage::peekNext() {
    int idx = alertHeapPeek();
    if (idx < 0) {
        ctx_.toast("Priority queue is empty.", "warn");
        return;
    }
    const Alert &a = alerts[idx];
    selectedAlertId_ = a.id;
    // Clear filters so the peeked alert is visible in the table.
    {
        QSignalBlocker b1(statusFilter_);
        QSignalBlocker b2(sevFilter_);
        statusFilter_->setCurrentIndex(0);
        sevFilter_->setCurrentIndex(0);
    }
    fillTable();
    selectAlertRow(a.id);
    ctx_.toast(QString("Next priority alert: #%1 [%2] %3 from %4")
                   .arg(a.id).arg(Ui::severityText(a.severity), Ui::ruleName(a.ruleId), Ui::qs(a.srcIp)),
               "info");
}

void AlertsPage::processNext() {
    if (alertCount == 0) {
        ctx_.toast("No alerts. Run detection first.", "warn");
        return;
    }
    int idx = processNextAlert();
    if (idx < 0) {
        ctx_.toast("No Open alerts in the priority queue.", "warn");
        return;
    }
    selectedAlertId_ = alerts[idx].id;
    ctx_.toast(QString("Alert #%1 assigned to %2 · Investigating. Priority queue now holds %3 open alert(s).")
                   .arg(alerts[idx].id).arg(Ui::analystLabel(alerts[idx].analyst)).arg(alertHeapSize()),
               "ok");
    if (ctx_.refreshAll) ctx_.refreshAll();
    selectAlertRow(selectedAlertId_);
}

void AlertsPage::undoLast() {
    if (!undoLastAlertAction()) {
        ctx_.toast("Nothing to undo (history stack is empty).", "warn");
        return;
    }
    ctx_.toast("Last alert action undone (status, analyst and resolved time restored).", "ok");
    if (ctx_.refreshAll) ctx_.refreshAll();
    selectAlertRow(selectedAlertId_);
}

void AlertsPage::changeStatus(int newStatus) {
    int idx = selectedAlertIndex();
    if (idx < 0) {
        ctx_.toast("Select an alert first.", "warn");
        return;
    }
    int id = alerts[idx].id;
    int oldStatus = alerts[idx].status;
    if (!updateAlertStatus(idx, newStatus)) {
        if (oldStatus == newStatus)
            ctx_.toast(QString("Alert #%1 is currently %2 — status was not changed.").arg(id).arg(Ui::alertStatusText(newStatus)), "info");
        else
            ctx_.toast("Status was not changed.", "warn");
        return;
    }
    const Alert &a = alerts[idx];
    if (newStatus == ALERT_RESOLVED || newStatus == ALERT_FALSE_POSITIVE) {
        ctx_.toast(QString("Alert #%1 is now %2 at simulated minute %3.")
                       .arg(id).arg(Ui::alertStatusText(newStatus)).arg(a.resolvedTime), "ok");
    } else if (newStatus == ALERT_INVESTIGATING) {
        ctx_.toast(QString("Alert #%1 is Investigating — analyst %2.").arg(id).arg(Ui::analystLabel(a.analyst)), "ok");
    } else {
        ctx_.toast(QString("Alert #%1 reopened and returned to the priority queue.").arg(id), "ok");
    }
    if (ctx_.refreshAll) ctx_.refreshAll();
    selectAlertRow(id);
}

void AlertsPage::showEscalations() {
    QDialog dlg(this);
    dlg.setWindowTitle("Unresolved alerts & escalation notifications");
    dlg.resize(720, 460);
    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    QLabel *head = Ui::makeMuted("");
    int unresolved = 0, notify = 0;
    QStringList lines;
    for (int i = 0; i < alertCount; i++) {
        const Alert &a = alerts[i];
        if (a.status != ALERT_OPEN && a.status != ALERT_INVESTIGATING) continue;
        unresolved++;
        bool high = a.severity == SEV_HIGH || a.severity == SEV_CRITICAL;
        if (high) notify++;
        QString line = QString("%1 alert #%2 [%3] %4%5")
                           .arg(QString(high ? ">>> ESCALATION NOTIFICATION:" : "Alert unresolved:"))
                           .arg(a.id)
                           .arg(Ui::severityText(a.severity), Ui::ruleName(a.ruleId),
                                high ? QString(" is unresolved since %1 (%2, analyst %3)")
                                           .arg(Ui::formatTime(a.time), Ui::alertStatusText(a.status),
                                                Ui::analystLabel(a.analyst))
                                     : QString(" — source %1, status %2").arg(Ui::qs(a.srcIp), Ui::alertStatusText(a.status)));
        lines << line;
    }
    head->setText(unresolved == 0
                      ? QStringLiteral("There are no unresolved alerts.")
                      : QString("%1 unresolved alert(s); %2 High/Critical alert(s) trigger escalation notifications.")
                            .arg(unresolved).arg(notify));
    lay->addWidget(head);
    QPlainTextEdit *box = new QPlainTextEdit();
    box->setReadOnly(true);
    box->setFont(QFont(Ui::monoFamily(), 9));
    box->setPlainText(lines.isEmpty() ? "All alerts are Resolved or marked False Positive." : lines.join("\n"));
    lay->addWidget(box, 1);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    lay->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    dlg.exec();
}

void AlertsPage::refresh() {
    if (selectedAlertId_ > 0 && alertIndexById(selectedAlertId_) < 0) selectedAlertId_ = -1;
    updateHeader();
    fillTable();
    updateHistory();
}
