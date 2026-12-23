#include "EventsPage.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

static QLabel *evKey(const QString &text) {
    QLabel *l = new QLabel(text);
    l->setStyleSheet("color: #7f93b0; font-size: 11px; background: transparent;");
    return l;
}

static QLabel *evValue() {
    QLabel *l = new QLabel("—");
    l->setStyleSheet("color: #e8f1fd; font-size: 11px; font-weight: 500; background: transparent;");
    l->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return l;
}

EventsPage::EventsPage(const Ui::AppContext &ctx, QWidget *parent) : QWidget(parent), ctx_(ctx) {
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    // ---- toolbar -----------------------------------------------------------
    QFrame *bar = Ui::makePanel();
    QHBoxLayout *barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(12, 9, 12, 9);
    barLay->setSpacing(9);
    QPushButton *genBtn = Ui::makePrimaryButton("Generate 1,200 events");
    QPushButton *procBtn = Ui::makeGhostButton("Process Queue");
    genBtn->setToolTip("Replace events, queue, hash table, AVL tree, tries, alerts and history with 1,200 fresh events");
    procBtn->setToolTip("Dequeue each event and index both IPs in the hash table, the timestamp in the AVL tree and IPs in the trie");
    barLay->addWidget(genBtn);
    barLay->addWidget(procBtn);
    barLay->addStretch(1);
    queueLabel_ = Ui::makeMuted("No events generated yet.");
    barLay->addWidget(queueLabel_);
    root->addWidget(bar);
    QObject::connect(genBtn, &QPushButton::clicked, this, [this] { if (ctx_.generateEvents) ctx_.generateEvents(); });
    QObject::connect(procBtn, &QPushButton::clicked, this, [this] { if (ctx_.processQueue) ctx_.processQueue(); });

    // ---- main split --------------------------------------------------------
    QHBoxLayout *main = new QHBoxLayout();
    main->setSpacing(14);

    QFrame *leftPanel = Ui::makePanel();
    QVBoxLayout *leftLay = new QVBoxLayout(leftPanel);
    leftLay->setContentsMargins(14, 12, 14, 12);
    leftLay->setSpacing(8);

    // Search / filter rows.
    QHBoxLayout *row1 = new QHBoxLayout();
    row1->setSpacing(8);
    ipEdit_ = new QLineEdit();
    ipEdit_->setPlaceholderText("IP address, e.g. 203.0.113.66");
    ipEdit_->setMaximumWidth(220);
    QPushButton *ipBtn = Ui::makeGhostButton("Search IP (hash)");
    idSpin_ = new QSpinBox();
    idSpin_->setRange(1, MAX_EVENTS);
    idSpin_->setValue(1083);
    idSpin_->setPrefix("ID ");
    idSpin_->setMaximumWidth(100);
    QPushButton *idBtn = Ui::makeGhostButton("Find ID (linear)");
    row1->addWidget(ipEdit_);
    row1->addWidget(ipBtn);
    row1->addSpacing(8);
    row1->addWidget(idSpin_);
    row1->addWidget(idBtn);
    row1->addStretch(1);
    leftLay->addLayout(row1);
    QObject::connect(ipBtn, &QPushButton::clicked, this, [this] { showIp(ipEdit_->text().trimmed(), true); });
    QObject::connect(ipEdit_, &QLineEdit::returnPressed, this, [this] { showIp(ipEdit_->text().trimmed(), true); });
    QObject::connect(idBtn, &QPushButton::clicked, this, [this] { showId(idSpin_->value(), true); });

    QHBoxLayout *row2 = new QHBoxLayout();
    row2->setSpacing(8);
    typeCombo_ = new QComboBox();
    typeCombo_->addItems({"Any type", "login_failed", "login_success", "connection", "service_access", "file_access"});
    sevCombo_ = new QComboBox();
    sevCombo_->addItems({"Any severity", "Low", "Medium", "High", "Critical"});
    dayCombo_ = new QComboBox();
    dayCombo_->addItem("Any day");
    for (int d = 1; d <= 7; d++) dayCombo_->addItem(QString("Day %1").arg(d));
    QPushButton *applyBtn = Ui::makeGhostButton("Apply filters");
    QPushButton *allBtn = Ui::makeGhostButton("Show all events");
    row2->addWidget(Ui::makeMuted("Quick filters:"));
    row2->addWidget(typeCombo_);
    row2->addWidget(sevCombo_);
    row2->addWidget(dayCombo_);
    row2->addWidget(applyBtn);
    row2->addWidget(allBtn);
    row2->addStretch(1);
    leftLay->addLayout(row2);
    QObject::connect(applyBtn, &QPushButton::clicked, this, [this] { showFiltered(true); });
    QObject::connect(allBtn, &QPushButton::clicked, this, [this] { showAll(); });

    viewLabel_ = new QLabel("No events yet — press Generate 1,200 events.");
    viewLabel_->setStyleSheet("color: #9fc4ea; font-size: 11px; font-weight: 600; background: transparent;");
    leftLay->addWidget(viewLabel_);

    table_ = Ui::makeTable({"Time", "ID", "Type", "Severity", "Source IP", "Destination IP",
                            "Service", "Source device", "Destination device"});
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(8, QHeaderView::Stretch);
    table_->verticalHeader()->setDefaultSectionSize(26);
    leftLay->addWidget(table_, 1);

    detailLabel_ = new QLabel("Select a row to inspect an event.");
    detailLabel_->setWordWrap(true);
    detailLabel_->setStyleSheet("color: #bcd0ea; font-family: 'JetBrains Mono'; font-size: 11px; "
                                "background: #081020; border: 1px solid #18253e; border-radius: 7px; padding: 7px 10px;");
    leftLay->addWidget(detailLabel_);
    QObject::connect(table_, &QTableWidget::cellClicked, this, [this](int row, int) { updateSelectedDetail(row); });
    main->addWidget(leftPanel, 1);

    // ---- right index panel -------------------------------------------------
    QFrame *rightPanel = Ui::makePanel();
    rightPanel->setMinimumWidth(318);
    rightPanel->setMaximumWidth(350);
    QVBoxLayout *rightLay = new QVBoxLayout(rightPanel);
    rightLay->setContentsMargins(14, 12, 14, 12);
    rightLay->setSpacing(8);
    rightLay->addWidget(Ui::makeSectionTitle("Index health"));
    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(6);
    int row = 0;
    auto addRow = [&](const QString &k, QLabel *&target) {
        grid->addWidget(evKey(k), row, 0);
        target = evValue();
        grid->addWidget(target, row, 1);
        row++;
    };
    addRow("Events in array", statIndexed_);
    addRow("FIFO queue", statQueue_);
    addRow("Hash table", statHash_);
    addRow("Longest chain", statChain_);
    addRow("AVL time index", statAvl_);
    addRow("AVL root", statRoot_);
    addRow("Observed-IP trie", statTrie_);
    grid->setColumnStretch(1, 1);
    rightLay->addLayout(grid);

    mixLabel_ = new QLabel("Generate and process events to see the mix.");
    mixLabel_->setWordWrap(true);
    mixLabel_->setStyleSheet("color: #9db3d1; font-size: 11px; background: #0a1424; border: 1px solid #172742; "
                             "border-radius: 7px; padding: 7px 9px;");
    rightLay->addWidget(mixLabel_);

    rightLay->addWidget(Ui::makeSectionTitle("Hash buckets & chains"));
    hashBox_ = new QPlainTextEdit();
    hashBox_->setReadOnly(true);
    hashBox_->setFont(QFont(Ui::monoFamily(), 8));
    hashBox_->setPlaceholderText("Processed IP entries and collision chains appear here.");
    rightLay->addWidget(hashBox_, 1);

    QPushButton *avlDeleteBtn = Ui::makeGhostButton("Remove event from AVL index…");
    avlDeleteBtn->setToolTip("Removes one event from the AVL time index only; the event array is unchanged");
    rightLay->addWidget(avlDeleteBtn);
    QObject::connect(avlDeleteBtn, &QPushButton::clicked, this, [this] { removeFromAvl(); });
    main->addWidget(rightPanel, 0);

    root->addLayout(main, 1);
}

// ---------------------------------------------------------------- helpers ----
void EventsPage::setView(const QVector<int> &indices, const QString &title) {
    currentView_ = indices;
    viewLabel_->setText(title);

    // Filling 1,200 rows while columns are in ResizeToContents mode makes
    // QHeaderView re-measure every row on each change (quadratic). Switch the
    // header to fixed/interactive for the bulk fill, then restore the modes
    // once so the widths are calculated a single time.
    QHeaderView *hh = table_->horizontalHeader();
    for (int c = 0; c < 9; c++) hh->setSectionResizeMode(c, QHeaderView::Fixed);

    table_->setUpdatesEnabled(false);
    table_->setRowCount(indices.size());
    for (int r = 0; r < indices.size(); r++) {
        int ei = indices[r];
        if (ei < 0 || ei >= eventCount) continue;
        const Event &e = events[ei];
        table_->setItem(r, 0, Ui::cell(Ui::formatTime(e.time), true));
        table_->setItem(r, 1, Ui::cell(QString::number(e.id), true));
        table_->setItem(r, 2, Ui::cell(Ui::eventTypeLabel(e.type)));
        QTableWidgetItem *sev = Ui::cell(Ui::severityText(e.severity));
        Ui::styleSeverityCell(sev, e.severity);
        table_->setItem(r, 3, sev);
        table_->setItem(r, 4, Ui::cell(Ui::qs(e.srcIp), true));
        table_->setItem(r, 5, Ui::cell(Ui::qs(e.dstIp), true));
        table_->setItem(r, 6, Ui::cell(e.service.empty() ? QStringLiteral("—") : Ui::qs(e.service), true));
        table_->setItem(r, 7, Ui::cell(Ui::qs(e.srcDevice)));
        table_->setItem(r, 8, Ui::cell(Ui::qs(e.dstDevice)));
    }
    table_->setUpdatesEnabled(true);
    for (int c = 0; c < 7; c++) hh->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    hh->setSectionResizeMode(7, QHeaderView::Stretch);
    hh->setSectionResizeMode(8, QHeaderView::Stretch);
    table_->clearSelection();
    detailLabel_->setText(indices.isEmpty()
                              ? "No events in the current view."
                              : QString("Showing %1 event(s). Select a row to inspect an event.").arg(indices.size()));
}

void EventsPage::showAll() {
    mode_ = AllEvents;
    typeCombo_->setCurrentIndex(0);
    sevCombo_->setCurrentIndex(0);
    dayCombo_->setCurrentIndex(0);
    if (eventCount == 0) {
        setView({}, "No events yet — press Generate 1,200 events.");
        return;
    }
    QVector<int> all;
    all.reserve(eventCount);
    for (int i = 0; i < eventCount; i++) all.append(i);
    setView(all, QString("All events in chronological order (%1 events · sorted by time, then ID)").arg(eventCount));
}

void EventsPage::showId(int id, bool announce) {
    mode_ = ById;
    lastId_ = id;
    if (eventCount == 0) {
        setView({}, "No events yet. Generate events first.");
        if (announce) ctx_.toast("No events yet. Generate events first.", "warn");
        return;
    }
    idSpin_->setValue(id);
    int idx = linearSearchEventById(id);
    if (idx == -1) {
        setView({}, QString("No event with ID %1.").arg(id));
        if (announce) ctx_.toast(QString("No event with ID %1.").arg(id), "warn");
        return;
    }
    setView({idx}, QString("Found event #%1 at array position %2 (linear search)").arg(id).arg(idx));
    updateSelectedDetail(0);
    table_->selectRow(0);
    if (announce) ctx_.toast(QString("Event #%1 found at array position %2.").arg(id).arg(idx), "ok");
}

void EventsPage::showIp(const QString &ip, bool announce) {
    if (ip.isEmpty()) {
        if (announce) ctx_.toast("Enter an IP address first.", "warn");
        return;
    }
    mode_ = ByIp;
    lastIp_ = ip;
    ipEdit_->setText(ip);
    if (eventCount == 0) {
        setView({}, "No events yet. Generate events first.");
        if (announce) ctx_.toast("No events yet. Generate events first.", "warn");
        return;
    }
    if (hashEntryCount == 0) {
        setView({}, "No events indexed yet. Process the incoming event queue first.");
        if (announce) ctx_.toast("No events indexed yet — process the incoming event queue first.", "warn");
        return;
    }
    HashEntry *entry = hashFind(ip.toStdString());
    if (!entry) {
        setView({}, QString("No indexed activity for %1.").arg(ip));
        if (announce) ctx_.toast(QString("No indexed activity for %1.").arg(ip), "info");
        return;
    }
    int idx[MAX_EVENTS];
    int n = collectEventsForIp(ip.toStdString(), idx);
    QVector<int> list;
    list.reserve(n);
    for (int i = 0; i < n; i++) list.append(idx[i]);
    setView(list, QString("Activity for %1 (alerts linked: %2) — %3 events, oldest first")
                      .arg(ip).arg(entry->alertCount).arg(n));
    if (announce) ctx_.toast(QString("%1 events linked to %2 (%3 alerts).").arg(n).arg(ip).arg(entry->alertCount), "ok");
}

void EventsPage::showFiltered(bool announce) {
    if (eventCount == 0) {
        setView({}, "No events yet. Generate events first.");
        if (announce) ctx_.toast("No events yet. Generate events first.", "warn");
        return;
    }
    mode_ = Filtered;
    int t = typeCombo_->currentIndex() - 1;      // -1 = any
    int s = sevCombo_->currentIndex();           // 0 = any, 1..4 severity
    int d = dayCombo_->currentIndex();           // 0 = any, 1..7 day
    int start = (d - 1) * MINUTES_PER_DAY;
    int end = start + MINUTES_PER_DAY - 1;
    QVector<int> list;
    for (int i = 0; i < eventCount; i++) {
        const Event &e = events[i];
        if (t >= 0 && e.type != t) continue;
        if (s >= 1 && e.severity != s) continue;
        if (d >= 1 && (e.time < start || e.time > end)) continue;
        list.append(i);
    }
    QStringList parts;
    parts << (t < 0 ? QStringLiteral("any type") : Ui::eventTypeLabel(t));
    parts << (s == 0 ? QStringLiteral("any severity") : Ui::severityText(s));
    parts << (d == 0 ? QStringLiteral("all days") : QString("Day %1").arg(d));
    setView(list, QString("Filtered events (%1) — %2 matching event(s)").arg(parts.join(" · ")).arg(list.size()));
    if (announce) ctx_.toast(QString("%1 matching event(s).").arg(list.size()), "info");
}

void EventsPage::applyMode() {
    switch (mode_) {
        case AllEvents: showAll(); break;
        case ById: showId(lastId_, false); break;
        case ByIp: showIp(lastIp_, false); break;
        case Filtered: showFiltered(false); break;
    }
}

void EventsPage::updateSelectedDetail(int row) {
    if (row < 0 || row >= currentView_.size()) return;
    int ei = currentView_[row];
    if (ei < 0 || ei >= eventCount) return;
    const Event &e = events[ei];
    detailLabel_->setText(
        QString("Event #%1 · %2 · %3 · %4\n%5 -> %6  ·  %7 -> %8  ·  service: %9  ·  array index %10")
            .arg(e.id).arg(Ui::formatTime(e.time), Ui::eventTypeLabel(e.type), Ui::severityText(e.severity),
                           Ui::qs(e.srcIp), Ui::qs(e.dstIp), Ui::qs(e.srcDevice), Ui::qs(e.dstDevice),
                           e.service.empty() ? QStringLiteral("—") : Ui::qs(e.service))
            .arg(ei));
}

void EventsPage::removeFromAvl() {
    if (!avlRoot) {
        ctx_.toast("AVL tree is empty — process the event queue first.", "warn");
        return;
    }
    bool ok = false;
    int id = QInputDialog::getInt(this, "Remove event from AVL time index",
                                  "Event ID to remove from the AVL index\n(the event array is not changed):",
                                  idSpin_->value(), 1, 100000, 1, &ok);
    if (!ok) return;
    int idx = linearSearchEventById(id);
    if (idx == -1) {
        ctx_.toast(QString("Event ID %1 not found.").arg(id), "warn");
        return;
    }
    int time = events[idx].time;
    if (avlRemove(time, idx)) {
        ctx_.toast(QString("Removed event %1 from AVL node %2 (the node stays if other events share that timestamp).")
                       .arg(id).arg(Ui::formatTime(time)), "ok");
        if (ctx_.refreshAll) ctx_.refreshAll();
    } else {
        ctx_.toast(QString("Event %1 was not in the time index.").arg(id), "warn");
    }
}

void EventsPage::updateIndexPanel() {
    // Summary mix.
    int byType[EVENT_TYPE_COUNT] = {0};
    int bySev[5] = {0};
    for (int i = 0; i < eventCount; i++) {
        if (events[i].type >= 0 && events[i].type < EVENT_TYPE_COUNT) byType[events[i].type]++;
        if (events[i].severity >= 1 && events[i].severity <= 4) bySev[events[i].severity]++;
    }
    mixLabel_->setText(QString(
        "<span style='color:#7f93b0'>Types</span> &nbsp; login_failed %1 · login_success %2 · connection %3 · service_access %4 · file_access %5<br>"
        "<span style='color:#7f93b0'>Severity</span> &nbsp; Low %6 · Medium %7 · High %8 · Critical %9")
                           .arg(byType[0]).arg(byType[1]).arg(byType[2]).arg(byType[3]).arg(byType[4])
                           .arg(bySev[1]).arg(bySev[2]).arg(bySev[3]).arg(bySev[4]));
    mixLabel_->setTextFormat(Qt::RichText);

    // Queue status bar.
    if (eventCount == 0) {
        queueLabel_->setText("No events generated yet.");
    } else if (queueSize() > 0) {
        queueLabel_->setText(QString("%1 event(s) waiting in the FIFO queue · press Process Queue to index them")
                                 .arg(queueSize()));
    } else {
        queueLabel_->setText(QString("%1 event(s) · all indexed (queue empty)").arg(eventCount));
    }

    statIndexed_->setText(eventCount == 0 ? QStringLiteral("0")
                                          : QString("%1 · %2 stamps").arg(eventCount).arg(avlNodeCount()));
    statQueue_->setText(queueSize() > 0 ? QString("%1 pending").arg(queueSize()) : QStringLiteral("empty"));
    statHash_->setText(hashEntryCount == 0 ? QStringLiteral("empty")
                                           : QString("%1 IPs · %2/%3 buckets").arg(hashEntryCount)
                                                 .arg(hashUsedBuckets()).arg(HASH_SIZE));
    statChain_->setText(hashEntryCount == 0 ? QStringLiteral("0") : QString::number(hashMaxChainLength()));
    statAvl_->setText(avlRoot ? QString("%1 nodes · h %2").arg(avlNodeCount()).arg(avlHeight(avlRoot))
                              : QStringLiteral("empty"));
    statRoot_->setText(avlRoot ? QString("%1 · balance %2").arg(Ui::formatTime(avlRoot->time)).arg(avlBalance(avlRoot))
                               : QStringLiteral("—"));
    statTrie_->setText(trieKeyCount(ipTrie) == 0 ? QStringLiteral("empty")
                                                 : QString("%1 keys · %2 nodes")
                                                       .arg(trieKeyCount(ipTrie)).arg(trieNodeCount(ipTrie)));

    // Hash buckets & collision chains.
    QStringList lines;
    if (hashEntryCount > 0) {
        lines << QString("%1 buckets · %2 IP entries · %3 used · longest chain %4")
                     .arg(HASH_SIZE).arg(hashEntryCount).arg(hashUsedBuckets()).arg(hashMaxChainLength());
        lines << "";
        for (int b = 0; b < HASH_SIZE; b++) {
            if (!hashTable[b]) continue;
            QString line = QString("[%1] ").arg(b, 3);
            for (HashEntry *e = hashTable[b]; e; e = e->next) {
                int n = 0;
                for (EventPtr *p = e->events; p; p = p->next) n++;
                line += Ui::qs(e->key) + QString(" (%1)").arg(n);
                if (e->next) line += " -> ";
            }
            lines << line;
        }
    } else {
        lines << "All buckets are empty. Process the event queue first.";
    }
    hashBox_->setPlainText(lines.join("\n"));
}

void EventsPage::refresh() {
    updateIndexPanel();
    if (eventCount == 0) {
        currentView_.clear();
        table_->setRowCount(0);
        viewLabel_->setText("No events yet — press Generate 1,200 events.");
        detailLabel_->setText("Select a row to inspect an event.");
        return;
    }
    applyMode();
}
