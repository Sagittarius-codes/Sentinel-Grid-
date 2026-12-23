> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

# Chapter 08 — Pages: Dashboard and Topology

This chapter covers the landing page and the interactive topology page. Each page is a plain
`QWidget` constructed with the shared `Ui::AppContext`, reading the core globals directly and
calling back into the shell for refreshes and toasts. Line numbers are 1-based and match the
committed files.

## `gui/src/pages/DashboardPage.h` — dashboard API (39 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef DASHBOARD_PAGE_H` … | Include guard. |
| 3–10 | `#include <QWidget>` … `class QTableWidget;` | Base widget, shared context and forward declarations of the widgets owned below.
| 11–14 | blank … `class DashboardPage : public QWidget {` | Comment and class declaration: a landing page with KPIs, charts, alerts and operational state.
| 15–17 | `public:` … `void refresh();` | Constructor and the refresh entry point called on navigation and after pipeline actions.
| 18–20 | blank … `Ui::AppContext ctx_;` | Private section and the copied callback bundle.
| 21–36 | `KpiCard *eventsCard_ = nullptr;` … `QLabel *emptyAlerts_ = nullptr;` | Non-owning pointers to every child widget that `refresh()` updates: four KPI cards, two bar charts, the severity legend, seven state labels, the alert table and the empty-state label.
| 37–39 | `};` … `#endif` | Ends the class and guard.

### Notes for `DashboardPage.h`

- Only widgets that change at refresh time are stored; static labels are created and forgotten.
- The header needs no Qt widget includes because all pointers are forward-declared.

## `gui/src/pages/DashboardPage.cpp` — dashboard layout and refresh (277 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–11 | `#include "DashboardPage.h"` … `#include <QVBoxLayout>` | Own header, the two custom widgets and the Qt classes used.
| 12–17 | blank … `}` | `valueLabel`: a bright 12 px value label used in the state panel.
| 18–23 | blank … `}` | `keyLabel`: the muted 11 px caption next to it.
| 24–28 | blank … `root->setSpacing(14);` | Constructor: zero-margin vertical root with 14 px spacing between the three bands.
| 29–45 | blank … `root->addLayout(kpis);` | KPI row: four `KpiCard`s (events, open alerts, high-risk, average resolution), each with an initial value/subtitle and an accent colour, added to a horizontal layout.
| 46–50 | blank … | Separator before the charts row.
| 51–64 | `QFrame *hourlyPanel = Ui::makePanel();` … `charts->addWidget(hourlyPanel, 3);` | Hourly-activity panel: a header row (section title, stretch, muted caption), the `BarChart` with a 196 px minimum, added with stretch 3.
| 65–84 | blank … `root->addLayout(charts, 1);` | Severity panel: header, chart, and a rich-text legend label; stretch 2 so it is narrower than the hourly chart; the charts row takes stretch 1 vertically.
| 85–88 | blank … `bottom->setSpacing(14);` | Separator and the bottom band layout.
| 89–103 | blank … `alertsLay->addLayout(alertsHead);` | High-priority alerts panel header: title, stretch, the empty-state label, and an "Open Alerts →" ghost button that navigates to page 4 through `ctx_.navigate`.
| 104–114 | blank … `bottom->addWidget(alertsPanel, 3);` | The alert table with six columns; rule stretches, everything else sizes to content; 168 px minimum height; panel stretch 3.
| 115–120 | blank … `stateLay->addWidget(Ui::makeSectionTitle("Operational state"));` | Operational-state panel and its title.
| 121–139 | blank … `stateLay->addLayout(grid);` | A grid with a small lambda `addRow(key, target)` that creates a caption and a right-aligned value label per row, called for devices, links, queue, hash, AVL, trie and suppressed duplicates.
| 140–143 | blank … `quick->setSpacing(8);` | Stretch to push the quick actions down, then the quick-action row.
| 144–157 | blank … `stateLay->addLayout(quick);` | Three shortcut buttons (Generate 1,200 / Process Queue / Run Detection) with tooltips and lambdas that call the matching `AppContext` callback only if it is set; the primary button gets the remaining width.
| 158–160 | blank … `}` | Adds the state panel (stretch 2) to the bottom band and the band to the root.
| 161–169 | blank … | `refresh` start: read the pending queue size, set the events KPI and either an empty hint or "distinct timestamps · queued".
| 170–177 | blank … `}` | Compute severity counts, high-risk total and the number of closed alerts with a valid resolved time.
| 178–182 | blank … | Open-alerts KPI: heap size as the value, and either a hint or total/suppressed as the subtitle.
| 183–188 | blank … | High-risk KPI: High + Critical as the value with a severity breakdown.
| 189–198 | blank … | Average-resolution KPI: an em dash when nothing is closed, otherwise minutes plus closed count and simulated clock.
| 199–211 | blank … | Hourly chart: labels "0"–"23"; empty data when there are no events, otherwise the 24 buckets from `hourlyActivity`.
| 212–224 | blank … | Severity chart: values only when alerts exist, and the rich-text legend with coloured dots and counts.
| 225–252 | blank … `emptyAlerts_->setVisible(alertCount == 0);` | Alert table: cleared, then filled from `sortedAlertsBySeverity` (insertion sort), skipping alerts below High and stopping at seven rows. Each row gets a styled severity cell, rule name, source IP, formatted time and styled status. The empty label is shown only when no alerts exist.
| 253–277 | blank … `}` | Operational state: counts undirected links (i < to) and active ones, then fills every value label with either "empty" or live statistics (online devices, active links, queue state, hash IPs/buckets, AVL nodes/height, trie keys/nodes, suppressed alerts).

### Notes for `DashboardPage.cpp`

- `refresh()` is written to be safe in every state: before events, before alerts, and after a full run.
- The table shows only High/Critical alerts on purpose; the Alerts page has the full queue.
- Panels use layout stretch factors (3:2) rather than fixed widths, so the page scales with the window.

## `gui/src/pages/TopologyPage.h` — topology page API (51 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef TOPOLOGY_PAGE_H` … | Include guard. |
| 3–13 | `#include <QWidget>` … `class TopologyMap;` | Base widget, shared context and forward declarations of every widget the page owns.
| 14–20 | blank … `void refresh();` | Comment, class declaration, constructor and refresh entry point.
| 21–34 | blank … `void showResult(const QString &text);` | Private actions: the six topology dialogs, algorithm runner, map-click handler, combo/table rebuilders and the result printer.
| 35–48 | `Ui::AppContext ctx_;` … `bool updating_;` | The context, the map, status/selection labels, algorithm/source/destination combos and their label, the run button, the result box, the tab widget, the two tables and a re-entrancy flag.
| 49–51 | `};` … `#endif` | Ends the class and guard.

### Notes for `TopologyPage.h`

- `updating_` guards refresh-time combo rebuilds from firing their change handlers.
- All widget pointers are non-owning; Qt layouts own the children.

## `gui/src/pages/TopologyPage.cpp` — interactive graph page (662 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–22 | `#include "TopologyPage.h"` … `#include <QVBoxLayout>` | Own header, the map widget and every Qt class used by the dialogs and tabs.
| 23–27 | blank … `}` | `nodeInList`: helper membership test for a `QVector<int>` (used when de-duplicating Prim's node highlight).
| 28–33 | blank … `}` | `linkIsActive`: scans one adjacency list for the other endpoint and returns its `active` flag (true if the link is absent, matching the "active by default" convention).
| 34–38 | blank … `root->setSpacing(12);` | Constructor: zero-margin root with 12 px spacing.
| 39–44 | blank … `barLay->setSpacing(8);` | Toolbar panel with compact margins.
| 45–64 | `QPushButton *addDev = ...` … `barLay->addStretch(1);` | Six ghost buttons (add/remove device, add/remove link, fail/restore device, cut/restore link) with explanatory tooltips, added to the toolbar.
| 65–75 | blank … `root->addWidget(bar);` | Rich-text legend explaining the node colours (router/switch/workstation/server/offline) and the toolbar's placement in the root layout.
| 76–82 | blank … `}` | Connects each toolbar button to its dialog method with capturing lambdas.
| 83–89 | blank … `left->setSpacing(8);` | Main split layout and the left column.
| 90–100 | blank … `main->addLayout(left, 1);` | The `TopologyMap`, its click callback wired to `onMapClick`, and a footer with the status label and selection label.
| 101–108 | blank … `tabs_->setMaximumWidth(410);` | The right-side panel and a tab widget constrained to 376–410 px.
| 109–117 | blank … `algoCombo_->addItems({...});` | Traverse tab: algorithm combo with the five options (BFS, DFS, Dijkstra, Prim, connected components).
| 118–127 | blank … `tLay->addLayout(form);` | Form layout with the algorithm, source/start and destination rows (the destination is only meaningful for Dijkstra).
| 128–139 | blank … `tabs_->addTab(traverseTab, "Traverse");` | Run/clear buttons, the read-only monospaced result box with an explanatory placeholder, and the tab registration.
| 140–152 | blank … `});` | A lambda enabling the destination widgets only for Dijkstra (index 2), connected to the combo's `currentIndexChanged` (with the `QOverload` cast because the signal is overloaded), plus run and clear-highlight connections.
| 153–165 | blank … `tabs_->addTab(devTab, "Devices");` | Devices tab: a five-column table (ID, type, IP, state, links) with the ID column stretched and the rest sized to content.
| 166–177 | blank … `tabs_->addTab(linkTab, "Links");` | Links tab: a four-column table (both endpoints, latency, state) with both endpoint columns stretched.
| 178–184 | blank … `}` | Adds the tabs to the side panel, the panel to the split, the split to the root, and initialises destination visibility.
| 185–191 | blank … `updating_ = false;` | `refresh`: sets the re-entrancy flag around combo and table rebuilds.
| 192–200 | blank … `tabs_->setTabText(2, ...);` | Counts undirected links, updates the status line (devices, links, online) and the tab captions with live counts.
| 201–216 | blank … `map_->update();` | Selection handling: if the selected index is now out of range it is cleared; otherwise the selection label shows id, type, IP and state; the map is repainted.
| 217–238 | blank … `}` | `rebuildCombos`: preserves the current choices, refills both combos with device ids, restores selections, ensures destination differs from source, and enables the run/source widgets only when devices exist (destination additionally only for Dijkstra).
| 239–270 | blank … `}` | `refreshTables`: refills the device table (id, type, mono IP, green/red state, degree) and the link table (one row per undirected edge with latency and UP/CUT colour).
| 271–277 | blank … `}` | `showResult`: sets the text and scrolls the result box back to the top.
| 278–284 | blank … `}` | `addDeviceDialog`: refuses when the table is full, toasting a warning.
| 285–304 | blank … `if (dlg.exec() != QDialog::Accepted) return;` | Modal dialog with id/IP line edits (with placeholder examples), a type combo and an OK/Cancel button box connected to accept/reject.
| 305–317 | blank … `}` | Reads the fields, calls `addDevice`, warns with a message box on rejection, and on success selects the new node on the map, toasts and refreshes everything.
| 318–343 | blank … `}` | `removeDeviceDialog`: refuses when empty, builds one descriptive item per device, asks with `QInputDialog`, maps the choice back to an index, removes it through the core, clears the map selection if needed, toasts and refreshes.
| 344–349 | blank … `}` | `addLinkDialog`: requires at least two devices.
| 350–369 | blank … `lay->addLayout(form);` | Dialog with endpoint combos (prefilled with all ids, destination defaulting to index 1) and a latency spin box (1–1000 ms, default 2).
| 370–385 | blank … `}` | Executes the dialog, calls `addLink`, warns on failure, toasts and refreshes on success.
| 386–417 | blank … `}` | `removeLinkDialog`: collects every undirected link as a descriptive item plus a parallel pair vector, asks, maps back and removes it, toasting the outcome.
| 418–439 | blank … `}` | `toggleDeviceDialog`: lists devices with their state and what clicking will do, toggles through `setDeviceOnline`, toasts with ok/warn styling and refreshes.
| 440–475 | blank … `}` | `toggleLinkDialog`: same pattern for links, using `linkIsActive` to invert the state and `setLinkActive` to apply it.
| 476–486 | blank … `}` | `onMapClick`: selects the clicked device in the source combo, keeps the destination different when Dijkstra is active, and refreshes.
| 487–507 | blank … `QString caption;` | `runAlgorithm` start: guard for an empty topology, resolve the source, cache the algorithm index and name, prepare arrays and highlight vectors.
| 508–516 | blank … `}` | BFS/DFS/components branch: run the chosen traversal; when nothing is reachable (offline source) show a result, clear the highlight, update the label and toast, then return.
| 517–524 | blank … `}` | Build the highlight from the visit order: every visited node, and an edge for each node with a valid parent. The `seen` vector is used by the components branch.
| 525–534 | blank … `}` | BFS output: header, visit sequence joined with arrows, a hop table, and the caption.
| 535–540 | blank … `}` | DFS output: header, preorder sequence and caption.
| 541–556 | blank … | Components output: count, connected list and disconnected list (marking offline devices), with captions.
| 557–565 | blank … `}` | Warns when fewer devices were reached than are online, then applies the highlight, updates the selection label and prints the result.
| 566–580 | blank … `}` | Dijkstra branch: resolve and validate the destination, run the algorithm, handle the offline source.
| 581–586 | blank … `}` | Highlight every settled node and its tree edge.
| 587–595 | blank … `}` | Distance table with a `-` for unreachable devices.
| 596–601 | blank … `}` | No-path case: message, highlight of the settled tree, caption and label.
| 602–619 | blank … `}` | Path case: build the path string, walk parents backwards from the destination to collect the final path (prepending so it reads source-first), derive its edges, set a caption with latency and endpoints, highlight only the path, and show it.
| 620–627 | blank … `}` | Prim branch: reject an offline start with a result, cleared highlight, label and toast.
| 628–643 | blank … `}` | Run Prim, start the output, add the source to the highlight, then print each MST edge and accumulate the total latency while collecting the highlighted nodes/edges.
| 644–654 | blank … `}` | Disconnected vs. connected message: compares the edge count with `onlineDeviceCount() - 1` and writes the matching caption and total.
| 655–658 | blank … `}` | Apply the Prim highlight, update the label and print the result.
| 659–662 | `}` … `}` | Refreshes all pages and appends a pointer to the Traverse tab when a caption exists.

### Notes for `TopologyPage.cpp`

- Every dialog validates through the core functions instead of duplicating rules; failure reasons are shown in one generic message.
- Highlight vectors are built from traversal output (order/parent) rather than recomputed, so the map always matches the printed result.
- The page reads `devices[]` directly but mutates it only through the core API (`addDevice`, `removeDevice`, `addLink`, `setLinkActive`, …).
- The destination combo is enabled only for Dijkstra, and is kept different from the source on map clicks.
