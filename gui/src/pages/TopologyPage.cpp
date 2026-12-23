#include "TopologyPage.h"
#include "widgets/TopologyMap.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextCursor>
#include <QVBoxLayout>

static bool nodeInList(const QVector<int> &list, int value) {
    for (int i = 0; i < list.size(); i++)
        if (list[i] == value) return true;
    return false;
}

static bool linkIsActive(int u, int v) {
    for (AdjNode *n = devices[u].head; n; n = n->next)
        if (n->to == v) return n->active;
    return true;
}

TopologyPage::TopologyPage(const Ui::AppContext &ctx, QWidget *parent) : QWidget(parent), ctx_(ctx) {
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    // ---- action toolbar + legend ------------------------------------------
    QFrame *bar = Ui::makePanel();
    QHBoxLayout *barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(12, 9, 12, 9);
    barLay->setSpacing(8);

    QPushButton *addDev = Ui::makeGhostButton("+ Device");
    QPushButton *remDev = Ui::makeGhostButton("− Device");
    QPushButton *addLink = Ui::makeGhostButton("+ Link");
    QPushButton *remLink = Ui::makeGhostButton("− Link");
    QPushButton *toggleDev = Ui::makeGhostButton("Fail / Restore Device");
    QPushButton *toggleLink = Ui::makeGhostButton("Cut / Restore Link");
    addDev->setToolTip("Add a new device to the adjacency list");
    remDev->setToolTip("Remove a device together with all of its links");
    addLink->setToolTip("Add an undirected weighted link between two devices");
    remLink->setToolTip("Remove a link from both adjacency lists");
    toggleDev->setToolTip("Simulate a device failure or restore an offline device");
    toggleLink->setToolTip("Cut a link so traversals skip it, or restore it");
    barLay->addWidget(addDev);
    barLay->addWidget(remDev);
    barLay->addWidget(addLink);
    barLay->addWidget(remLink);
    barLay->addWidget(toggleDev);
    barLay->addWidget(toggleLink);
    barLay->addStretch(1);

    QLabel *legend = new QLabel(QString(
        "<span style='color:#38bdf8'>●</span> Router &nbsp; "
        "<span style='color:#a78bfa'>●</span> Switch &nbsp; "
        "<span style='color:#60a5fa'>●</span> Workstation &nbsp; "
        "<span style='color:#34d399'>●</span> Server &nbsp; "
        "<span style='color:#52627d'>●</span> Offline"));
    legend->setStyleSheet("font-size: 11px; color: #9db3d1; background: transparent; padding-right: 4px;");
    legend->setTextFormat(Qt::RichText);
    barLay->addWidget(legend);
    root->addWidget(bar);

    QObject::connect(addDev, &QPushButton::clicked, this, [this] { addDeviceDialog(); });
    QObject::connect(remDev, &QPushButton::clicked, this, [this] { removeDeviceDialog(); });
    QObject::connect(addLink, &QPushButton::clicked, this, [this] { addLinkDialog(); });
    QObject::connect(remLink, &QPushButton::clicked, this, [this] { removeLinkDialog(); });
    QObject::connect(toggleDev, &QPushButton::clicked, this, [this] { toggleDeviceDialog(); });
    QObject::connect(toggleLink, &QPushButton::clicked, this, [this] { toggleLinkDialog(); });

    // ---- map + side panel ---------------------------------------------------
    QHBoxLayout *main = new QHBoxLayout();
    main->setSpacing(14);

    QVBoxLayout *left = new QVBoxLayout();
    left->setSpacing(8);
    map_ = new TopologyMap();
    map_->onDeviceClicked = [this](int index) { onMapClick(index); };
    left->addWidget(map_, 1);
    QHBoxLayout *mapFoot = new QHBoxLayout();
    statusLabel_ = Ui::makeMuted("Loading topology…");
    selectionLabel_ = new QLabel("Click a device card to select it.");
    selectionLabel_->setStyleSheet("color: #8fb3d9; font-size: 11px; background: transparent;");
    mapFoot->addWidget(statusLabel_, 1);
    mapFoot->addWidget(selectionLabel_);
    left->addLayout(mapFoot);
    main->addLayout(left, 1);

    QFrame *side = Ui::makePanel();
    QVBoxLayout *sideLay = new QVBoxLayout(side);
    sideLay->setContentsMargins(12, 12, 12, 12);
    sideLay->setSpacing(8);
    tabs_ = new QTabWidget();
    tabs_->setMinimumWidth(376);
    tabs_->setMaximumWidth(410);

    // Traverse tab.
    QWidget *traverseTab = new QWidget();
    QVBoxLayout *tLay = new QVBoxLayout(traverseTab);
    tLay->setContentsMargins(12, 12, 12, 12);
    tLay->setSpacing(8);
    algoCombo_ = new QComboBox();
    algoCombo_->addItems({"BFS traversal", "DFS traversal", "Dijkstra shortest path",
                          "Prim minimum spanning tree", "Connected components"});
    QFormLayout *form = new QFormLayout();
    form->setHorizontalSpacing(10);
    form->setVerticalSpacing(8);
    srcCombo_ = new QComboBox();
    dstCombo_ = new QComboBox();
    dstLabel_ = new QLabel("Destination");
    form->addRow("Algorithm", algoCombo_);
    form->addRow("Source / start", srcCombo_);
    form->addRow(dstLabel_, dstCombo_);
    tLay->addLayout(form);
    QHBoxLayout *runRow = new QHBoxLayout();
    runBtn_ = Ui::makePrimaryButton("Run algorithm");
    QPushButton *clearBtn = Ui::makeGhostButton("Clear highlight");
    runRow->addWidget(runBtn_, 1);
    runRow->addWidget(clearBtn);
    tLay->addLayout(runRow);
    resultBox_ = new QPlainTextEdit();
    resultBox_->setReadOnly(true);
    resultBox_->setFont(QFont(Ui::monoFamily(), 9));
    resultBox_->setPlaceholderText("Choose an algorithm and press Run.\nResults appear here; visited nodes, tree links or the shortest path glow on the map.");
    tLay->addWidget(resultBox_, 1);
    tabs_->addTab(traverseTab, "Traverse");

    auto updateDstVisibility = [this] {
        bool needDst = algoCombo_->currentIndex() == 2;
        dstCombo_->setEnabled(needDst);
        dstLabel_->setEnabled(needDst);
    };
    QObject::connect(algoCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                     [updateDstVisibility](int) { updateDstVisibility(); });
    QObject::connect(runBtn_, &QPushButton::clicked, this, [this] { runAlgorithm(); });
    QObject::connect(clearBtn, &QPushButton::clicked, this, [this] {
        map_->clearHighlight();
        selectionLabel_->setText("Highlight cleared.");
    });

    // Devices tab.
    QWidget *devTab = new QWidget();
    QVBoxLayout *devLay = new QVBoxLayout(devTab);
    devLay->setContentsMargins(8, 8, 8, 8);
    devicesTable_ = Ui::makeTable({"Device ID", "Type", "IP address", "State", "Links"});
    devicesTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    devicesTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    devicesTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    devicesTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    devicesTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    devLay->addWidget(devicesTable_);
    tabs_->addTab(devTab, "Devices");

    // Links tab.
    QWidget *linkTab = new QWidget();
    QVBoxLayout *linkLay = new QVBoxLayout(linkTab);
    linkLay->setContentsMargins(8, 8, 8, 8);
    linksTable_ = Ui::makeTable({"Endpoint A", "Endpoint B", "Latency", "State"});
    linksTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    linksTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    linksTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    linksTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    linkLay->addWidget(linksTable_);
    tabs_->addTab(linkTab, "Links");

    sideLay->addWidget(tabs_);
    main->addWidget(side, 0);
    root->addLayout(main, 1);

    updateDstVisibility();
}

// ---------------------------------------------------------------- refresh ----
void TopologyPage::refresh() {
    updating_ = true;
    rebuildCombos();
    refreshTables();
    updating_ = false;

    int links = 0;
    for (int i = 0; i < deviceCount; i++)
        for (AdjNode *n = devices[i].head; n; n = n->next)
            if (i < n->to) links++;
    statusLabel_->setText(QString("%1 device(s) · %2 link(s) · %3 online · simulated topology")
                              .arg(deviceCount).arg(links).arg(onlineDeviceCount()));
    tabs_->setTabText(1, QString("Devices (%1)").arg(deviceCount));
    tabs_->setTabText(2, QString("Links (%1)").arg(links));

    int sel = map_->selectedDevice();
    if (sel >= deviceCount) {
        map_->setSelectedDevice(-1);
        sel = -1;
    }
    if (sel >= 0 && sel < deviceCount) {
        const Device &d = devices[sel];
        selectionLabel_->setText(QString("Selected: %1 · %2 · %3 · %4")
                                     .arg(Ui::qs(d.id), Ui::deviceTypeText(d.type), Ui::qs(d.ip),
                                          d.online ? QStringLiteral("ONLINE") : QStringLiteral("OFFLINE")));
    } else {
        selectionLabel_->setText("Click a device card to select it.");
    }
    map_->update();
}

void TopologyPage::rebuildCombos() {
    QString oldSrc = srcCombo_->currentText();
    QString oldDst = dstCombo_->currentText();
    srcCombo_->clear();
    dstCombo_->clear();
    for (int i = 0; i < deviceCount; i++) {
        QString id = Ui::qs(devices[i].id);
        srcCombo_->addItem(id);
        dstCombo_->addItem(id);
    }
    int si = srcCombo_->findText(oldSrc);
    if (si >= 0) srcCombo_->setCurrentIndex(si);
    int di = dstCombo_->findText(oldDst);
    if (di >= 0) dstCombo_->setCurrentIndex(di);
    else if (dstCombo_->count() > 1 && dstCombo_->currentIndex() == srcCombo_->currentIndex())
        dstCombo_->setCurrentIndex((srcCombo_->currentIndex() + 1) % dstCombo_->count());
    bool enabled = deviceCount > 0;
    runBtn_->setEnabled(enabled);
    srcCombo_->setEnabled(enabled);
    dstCombo_->setEnabled(enabled && algoCombo_->currentIndex() == 2);
}

void TopologyPage::refreshTables() {
    devicesTable_->setRowCount(0);
    for (int i = 0; i < deviceCount; i++) {
        const Device &d = devices[i];
        int r = devicesTable_->rowCount();
        devicesTable_->insertRow(r);
        devicesTable_->setItem(r, 0, Ui::cell(Ui::qs(d.id)));
        devicesTable_->setItem(r, 1, Ui::cell(Ui::deviceTypeText(d.type)));
        devicesTable_->setItem(r, 2, Ui::cell(Ui::qs(d.ip), true));
        QTableWidgetItem *st = Ui::cell(d.online ? "Online" : "Offline");
        st->setForeground(d.online ? Ui::Color::green() : Ui::Color::red());
        devicesTable_->setItem(r, 3, st);
        int deg = 0;
        for (AdjNode *n = d.head; n; n = n->next) deg++;
        devicesTable_->setItem(r, 4, Ui::cell(QString::number(deg), true, Qt::AlignCenter));
    }
    linksTable_->setRowCount(0);
    for (int i = 0; i < deviceCount; i++) {
        for (AdjNode *n = devices[i].head; n; n = n->next) {
            if (i >= n->to) continue;
            int r = linksTable_->rowCount();
            linksTable_->insertRow(r);
            linksTable_->setItem(r, 0, Ui::cell(Ui::qs(devices[i].id)));
            linksTable_->setItem(r, 1, Ui::cell(Ui::qs(devices[n->to].id)));
            linksTable_->setItem(r, 2, Ui::cell(QString("%1 ms").arg(n->latency), true));
            QTableWidgetItem *st = Ui::cell(n->active ? "UP" : "CUT");
            st->setForeground(n->active ? Ui::Color::green() : Ui::Color::red());
            linksTable_->setItem(r, 3, st);
        }
    }
}

void TopologyPage::showResult(const QString &text) {
    resultBox_->setPlainText(text);
    QTextCursor c = resultBox_->textCursor();
    c.movePosition(QTextCursor::Start);
    resultBox_->setTextCursor(c);
}

// --------------------------------------------------------------- dialogs -----
void TopologyPage::addDeviceDialog() {
    if (deviceCount >= MAX_DEVICES) {
        ctx_.toast("Device table is full (20 devices).", "warn");
        return;
    }
    QDialog dlg(this);
    dlg.setWindowTitle("Add device");
    dlg.setMinimumWidth(360);
    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    QFormLayout *form = new QFormLayout();
    QLineEdit *idEdit = new QLineEdit();
    idEdit->setPlaceholderText("e.g. test-router");
    QLineEdit *ipEdit = new QLineEdit();
    ipEdit->setPlaceholderText("e.g. 10.0.9.1");
    QComboBox *typeCombo = new QComboBox();
    typeCombo->addItems({"Router", "Switch", "Workstation", "Server"});
    form->addRow("Device ID", idEdit);
    form->addRow("IP address", ipEdit);
    form->addRow("Type", typeCombo);
    lay->addLayout(form);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    lay->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() != QDialog::Accepted) return;

    string id = idEdit->text().trimmed().toStdString();
    string ip = ipEdit->text().trimmed().toStdString();
    int idx = addDevice(id, ip, typeCombo->currentIndex());
    if (idx < 0) {
        QMessageBox::warning(this, "Add device",
                             "Could not add device (duplicate ID/IP, empty field, or table full).");
        return;
    }
    map_->setSelectedDevice(idx);
    ctx_.toast(QString("Added %1 as %2.").arg(Ui::qs(id), Ui::deviceTypeText(typeCombo->currentIndex())), "ok");
    if (ctx_.refreshAll) ctx_.refreshAll();
}

void TopologyPage::removeDeviceDialog() {
    if (deviceCount == 0) {
        ctx_.toast("No devices to remove.", "warn");
        return;
    }
    QStringList items;
    for (int i = 0; i < deviceCount; i++)
        items << QString("%1 — %2 (%3)").arg(Ui::qs(devices[i].id), Ui::deviceTypeText(devices[i].type),
                                             devices[i].online ? "online" : "offline");
    bool ok = false;
    QString pick = QInputDialog::getItem(this, "Remove device", "Device to remove (its links are removed too):",
                                         items, 0, false, &ok);
    if (!ok || pick.isEmpty()) return;
    int idx = items.indexOf(pick);
    if (idx < 0 || idx >= deviceCount) return;
    string id = devices[idx].id;
    string shown = id;
    if (removeDevice(id)) {
        if (map_->selectedDevice() == idx) map_->setSelectedDevice(-1);
        ctx_.toast(QString("Device %1 and its links removed.").arg(Ui::qs(shown)), "ok");
        if (ctx_.refreshAll) ctx_.refreshAll();
    } else {
        ctx_.toast("Could not remove device.", "error");
    }
}

void TopologyPage::addLinkDialog() {
    if (deviceCount < 2) {
        ctx_.toast("Add at least two devices before creating a link.", "warn");
        return;
    }
    QDialog dlg(this);
    dlg.setWindowTitle("Add link");
    dlg.setMinimumWidth(360);
    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    QFormLayout *form = new QFormLayout();
    QComboBox *aCombo = new QComboBox();
    QComboBox *bCombo = new QComboBox();
    for (int i = 0; i < deviceCount; i++) {
        aCombo->addItem(Ui::qs(devices[i].id));
        bCombo->addItem(Ui::qs(devices[i].id));
    }
    bCombo->setCurrentIndex(1);
    QSpinBox *latency = new QSpinBox();
    latency->setRange(1, 1000);
    latency->setValue(2);
    latency->setSuffix(" ms");
    form->addRow("First device", aCombo);
    form->addRow("Second device", bCombo);
    form->addRow("Latency", latency);
    lay->addLayout(form);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    lay->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() != QDialog::Accepted) return;

    string a = aCombo->currentText().toStdString();
    string b = bCombo->currentText().toStdString();
    if (!addLink(a, b, latency->value())) {
        QMessageBox::warning(this, "Add link",
                             "Could not add link (same device, duplicate link, unknown device, or invalid latency).");
        return;
    }
    ctx_.toast(QString("Link added: %1 <-> %2 (%3 ms).").arg(Ui::qs(a), Ui::qs(b)).arg(latency->value()), "ok");
    if (ctx_.refreshAll) ctx_.refreshAll();
}

void TopologyPage::removeLinkDialog() {
    QStringList items;
    QVector<QPair<int, int>> pairs;
    for (int i = 0; i < deviceCount; i++)
        for (AdjNode *n = devices[i].head; n; n = n->next)
            if (i < n->to) {
                items << QString("%1 — %2 (%3 ms, %4)")
                             .arg(Ui::qs(devices[i].id), Ui::qs(devices[n->to].id))
                             .arg(n->latency)
                             .arg(n->active ? "UP" : "CUT");
                pairs.append(qMakePair(i, n->to));
            }
    if (items.isEmpty()) {
        ctx_.toast("No links to remove.", "warn");
        return;
    }
    bool ok = false;
    QString pick = QInputDialog::getItem(this, "Remove link", "Link to remove:", items, 0, false, &ok);
    if (!ok || pick.isEmpty()) return;
    int idx = items.indexOf(pick);
    if (idx < 0 || idx >= pairs.size()) return;
    int u = pairs[idx].first, v = pairs[idx].second;
    if (u >= deviceCount || v >= deviceCount) return;
    string a = devices[u].id, b = devices[v].id;
    if (removeLink(a, b)) {
        ctx_.toast(QString("Link removed: %1 <-> %2.").arg(Ui::qs(a), Ui::qs(b)), "ok");
        if (ctx_.refreshAll) ctx_.refreshAll();
    } else {
        ctx_.toast("Could not remove link.", "error");
    }
}

void TopologyPage::toggleDeviceDialog() {
    if (deviceCount == 0) {
        ctx_.toast("No devices in the topology.", "warn");
        return;
    }
    QStringList items;
    for (int i = 0; i < deviceCount; i++)
        items << QString("%1 — %2").arg(Ui::qs(devices[i].id),
                                       devices[i].online ? "ONLINE (click to fail)" : "OFFLINE (click to restore)");
    bool ok = false;
    QString pick = QInputDialog::getItem(this, "Simulate device failure / restore", "Device:", items, 0, false, &ok);
    if (!ok || pick.isEmpty()) return;
    int idx = items.indexOf(pick);
    if (idx < 0 || idx >= deviceCount) return;
    bool makeOnline = !devices[idx].online;
    setDeviceOnline(idx, makeOnline);
    ctx_.toast(QString("%1 is now %2%3")
                   .arg(Ui::qs(devices[idx].id), QString(makeOnline ? "ONLINE" : "OFFLINE"),
                        QString(makeOnline ? "." : " (simulated failure).")),
               makeOnline ? "ok" : "warn");
    if (ctx_.refreshAll) ctx_.refreshAll();
}

void TopologyPage::toggleLinkDialog() {
    QStringList items;
    QVector<QPair<int, int>> pairs;
    for (int i = 0; i < deviceCount; i++)
        for (AdjNode *n = devices[i].head; n; n = n->next)
            if (i < n->to) {
                items << QString("%1 — %2 (%3 ms) — %4")
                             .arg(Ui::qs(devices[i].id), Ui::qs(devices[n->to].id))
                             .arg(n->latency)
                             .arg(n->active ? "UP (click to cut)" : "CUT (click to restore)");
                pairs.append(qMakePair(i, n->to));
            }
    if (items.isEmpty()) {
        ctx_.toast("No links in the topology.", "warn");
        return;
    }
    bool ok = false;
    QString pick = QInputDialog::getItem(this, "Simulate link cut / restore", "Link:", items, 0, false, &ok);
    if (!ok || pick.isEmpty()) return;
    int idx = items.indexOf(pick);
    if (idx < 0 || idx >= pairs.size()) return;
    int u = pairs[idx].first, v = pairs[idx].second;
    if (u >= deviceCount || v >= deviceCount) return;
    bool makeUp = !linkIsActive(u, v);
    string a = devices[u].id, b = devices[v].id;
    if (setLinkActive(a, b, makeUp)) {
        ctx_.toast(QString("Link %1 <-> %2 is now %3.").arg(Ui::qs(a), Ui::qs(b),
                                                           QString(makeUp ? "restored (UP)." : "CUT.")),
                   makeUp ? "ok" : "warn");
        if (ctx_.refreshAll) ctx_.refreshAll();
    } else {
        ctx_.toast("Link not found.", "warn");
    }
}

void TopologyPage::onMapClick(int index) {
    if (index < 0 || index >= deviceCount) return;
    QString id = Ui::qs(devices[index].id);
    int si = srcCombo_->findText(id);
    if (si >= 0) srcCombo_->setCurrentIndex(si);
    if (algoCombo_->currentIndex() == 2 && dstCombo_->currentIndex() == si) {
        if (dstCombo_->count() > 1) dstCombo_->setCurrentIndex((si + 1) % dstCombo_->count());
    }
    refresh();
}

// ------------------------------------------------------------- algorithms ----
void TopologyPage::runAlgorithm() {
    if (deviceCount == 0) {
        ctx_.toast("No devices in the topology.", "warn");
        return;
    }
    int src = findDevice(srcCombo_->currentText().toStdString());
    if (src < 0) {
        ctx_.toast("Select a valid source device.", "warn");
        return;
    }
    const int algo = algoCombo_->currentIndex();
    const QString srcName = Ui::qs(devices[src].id);
    int hops[MAX_DEVICES], parent[MAX_DEVICES], order[MAX_DEVICES];
    for (int i = 0; i < MAX_DEVICES; i++) parent[i] = -1;
    QStringList out;
    QVector<int> hlNodes;
    QVector<QPair<int, int>> hlEdges;
    QString caption;

    if (algo == 0 || algo == 1 || algo == 4) {
        int n = (algo == 1) ? graphDfs(src, order, parent) : graphBfs(src, hops, parent, order);
        if (n == 0) {
            showResult("Source device is offline; nothing reachable.");
            map_->clearHighlight();
            selectionLabel_->setText(QString("%1 is offline.").arg(srcName));
            ctx_.toast(QString("%1 is offline — nothing reachable.").arg(srcName), "warn");
            return;
        }
        QVector<bool> seen(deviceCount, false);
        for (int i = 0; i < n; i++) {
            int v = order[i];
            if (v < 0 || v >= deviceCount) continue;
            hlNodes.append(v);
            seen[v] = true;
            if (parent[v] >= 0 && parent[v] < deviceCount) hlEdges.append(qMakePair(parent[v], v));
        }
        if (algo == 0) {
            out << QString("BFS from %1 — visit order (queue, level by level):").arg(srcName);
            QStringList seq;
            for (int i = 0; i < n; i++) seq << Ui::qs(devices[order[i]].id);
            out << "  " + seq.join(" -> ");
            out << "";
            out << "  Device            Hops";
            for (int i = 0; i < n; i++)
                out << QString("  %1 %2").arg(Ui::qs(devices[order[i]].id), -16).arg(hops[order[i]]);
            caption = QString("BFS from %1 · %2 device(s) reached").arg(srcName).arg(n);
        } else if (algo == 1) {
            out << QString("DFS from %1 — recursive preorder:").arg(srcName);
            QStringList seq;
            for (int i = 0; i < n; i++) seq << Ui::qs(devices[order[i]].id);
            out << "  " + seq.join(" -> ");
            caption = QString("DFS from %1 · %2 device(s) reached").arg(srcName).arg(n);
        } else {
            int count = 0;
            for (int i = 0; i < deviceCount; i++) if (seen[i]) count++;
            QStringList conn, disc;
            for (int i = 0; i < n; i++) conn << Ui::qs(devices[order[i]].id);
            int discCount = 0;
            for (int i = 0; i < deviceCount; i++) {
                if (!seen[i]) {
                    disc << (Ui::qs(devices[i].id) + (devices[i].online ? "" : " (offline)"));
                    discCount++;
                }
            }
            out << QString("Connected to %1 (%2): %3").arg(srcName).arg(count).arg(conn.isEmpty() ? "none" : conn.join(", "));
            out << QString("Disconnected from %1: %2").arg(srcName).arg(discCount == 0 ? "none" : disc.join(", "));
            caption = QString("Connectivity from %1 · %2 connected").arg(srcName).arg(count);
        }
        int online = onlineDeviceCount();
        if (n < online) {
            out << "";
            out << QString("%1 online device(s) not reachable from %2 (failed device or cut link).")
                       .arg(online - n).arg(srcName);
        }
        map_->setHighlight(hlNodes, hlEdges, caption);
        selectionLabel_->setText(caption);
        showResult(out.join("\n"));
    } else if (algo == 2) {
        int dst = findDevice(dstCombo_->currentText().toStdString());
        if (dst < 0) {
            ctx_.toast("Select a valid destination device.", "warn");
            return;
        }
        const QString dstName = Ui::qs(devices[dst].id);
        int dist[MAX_DEVICES];
        int n = graphDijkstra(src, dist, parent, order);
        if (n == 0) {
            showResult("Source device is offline.");
            map_->clearHighlight();
            selectionLabel_->setText(QString("%1 is offline.").arg(srcName));
            return;
        }
        for (int i = 0; i < n; i++) {
            int v = order[i];
            if (v < 0 || v >= deviceCount) continue;
            hlNodes.append(v);
            if (parent[v] >= 0 && parent[v] < deviceCount) hlEdges.append(qMakePair(parent[v], v));
        }
        out << QString("Dijkstra from %1 — settled distances:").arg(srcName);
        out << "";
        out << "  Device            Latency";
        for (int i = 0; i < n; i++) {
            int v = order[i];
            if (v < 0 || v >= deviceCount) continue;
            out << QString("  %1 %2").arg(Ui::qs(devices[v].id), -16)
                       .arg(dist[v] == -1 ? "-" : QString("%1 ms").arg(dist[v]));
        }
        out << "";
        if (dist[dst] == -1) {
            out << QString("No active path from %1 to %2.").arg(srcName, dstName);
            caption = QString("Dijkstra from %1 · no path to %2").arg(srcName, dstName);
            map_->setHighlight(hlNodes, hlEdges, caption);
            selectionLabel_->setText(caption);
        } else {
            QString path = Ui::qs(buildPath(src, dst, parent));
            out << QString("Shortest path (%1 ms): %2").arg(dist[dst]).arg(path);
            // Highlight only the final shortest path.
            QVector<int> pathNodes;
            QVector<QPair<int, int>> pathEdges;
            int cur = dst;
            while (cur >= 0 && cur < deviceCount && pathNodes.size() < MAX_DEVICES) {
                pathNodes.prepend(cur);
                if (cur == src) break;
                cur = parent[cur];
            }
            for (int i = 1; i < pathNodes.size(); i++) pathEdges.append(qMakePair(pathNodes[i - 1], pathNodes[i]));
            caption = QString("Dijkstra · %1 ms · %2 -> %3").arg(dist[dst]).arg(srcName, dstName);
            map_->setHighlight(pathNodes, pathEdges, caption);
            selectionLabel_->setText(caption + " — " + path);
        }
        showResult(out.join("\n"));
    } else if (algo == 3) {
        if (!devices[src].online) {
            showResult("Start device is offline.");
            map_->clearHighlight();
            selectionLabel_->setText(QString("%1 is offline.").arg(srcName));
            ctx_.toast(QString("%1 is offline — Prim cannot start there.").arg(srcName), "warn");
            return;
        }
        int u[MAX_DEVICES], v[MAX_DEVICES], w[MAX_DEVICES];
        int edges = graphPrim(src, u, v, w);
        int total = 0;
        out << QString("Prim minimum-latency spanning tree from %1:").arg(srcName);
        out << "";
        hlNodes.append(src);
        for (int i = 0; i < edges; i++) {
            out << QString("  %1 - %2 %3 ms")
                       .arg(Ui::qs(devices[u[i]].id), -15)
                       .arg(Ui::qs(devices[v[i]].id), -15)
                       .arg(w[i]);
            total += w[i];
            hlEdges.append(qMakePair(u[i], v[i]));
            if (!nodeInList(hlNodes, u[i])) hlNodes.append(u[i]);
            if (!nodeInList(hlNodes, v[i])) hlNodes.append(v[i]);
        }
        out << "";
        int need = onlineDeviceCount() - 1;
        if (edges < need) {
            out << QString("Network is disconnected: tree covers %1 of %2 online devices. Total shown: %3 ms")
                       .arg(edges + 1).arg(onlineDeviceCount()).arg(total);
            caption = QString("Prim · disconnected · %1 of %2 online devices · %3 ms")
                          .arg(edges + 1).arg(onlineDeviceCount()).arg(total);
        } else {
            out << QString("Total tree latency: %1 ms (%2 links)").arg(total).arg(edges);
            caption = QString("Prim MST from %1 · %2 links · %3 ms").arg(srcName).arg(edges).arg(total);
        }
        map_->setHighlight(hlNodes, hlEdges, caption);
        selectionLabel_->setText(caption);
        showResult(out.join("\n"));
    }

    if (ctx_.refreshAll) ctx_.refreshAll();
    selectionLabel_->setText(caption + (caption.isEmpty() ? "" : " — see Traverse tab"));
}
