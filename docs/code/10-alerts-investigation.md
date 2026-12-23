> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

# Chapter 10 — Pages: Alerts and Investigation

This chapter covers the alert-workflow page and the investigation workbench. Both operate on live
core state and use the shared `Ui::AppContext` for refreshes and toasts. Line numbers are 1-based
and match the committed files.

## `gui/src/pages/AlertsPage.h` — alerts page API (55 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef ALERTS_PAGE_H` … | Include guard. |
| 3–15 | `#include <QVector>` … `class QTableWidget;` | Qt value types, shared context and forward declarations.
| 16–21 | blank … `void refresh();` | Comment, class declaration, constructor and refresh.
| 22–23 | blank … `private:` | Private section.
| 24–35 | `void fillTable();` … `void showEscalations();` | Internal actions: rebuild the table, header, history and card; react to selection; select by alert id; resolve the selected index; peek/process/undo; change status; show escalations.
| 36–52 | blank … `int selectedAlertId_ = -1;` | Widgets, the row→alert map (the table is sorted/filtered, so row indices are not alert indices) and the currently selected alert id.
| 53–55 | `};` … `#endif` | Ends the class and guard.

### Notes for `AlertsPage.h`

- Tracking the selection by alert **id** (not row) keeps it stable across sorting and filtering.
- `rowToAlert_` is the only correct way to map a clicked row back to an alert.

## `gui/src/pages/AlertsPage.cpp` — priority queue workflow (440 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–18 | `#include "AlertsPage.h"` … `#include <QVBoxLayout>` | Own header, the incident card and all Qt classes used.
| 19–23 | blank … `root->setSpacing(12);` | Constructor and root layout.
| 24–33 | blank … `barLay->addWidget(summaryLabel_, 1);` | Toolbar: section title and the summary label (styled, stretched).
| 34–43 | `QPushButton *peekBtn = ...` … `root->addWidget(bar);` | Peek / Process / Undo buttons with tooltips, added to the bar, and the bar added to the root.
| 44–46 | blank … `});` | Connects the three buttons to their member actions.
| 47–53 | blank … `left->setSpacing(12);` | Body split and left column.
| 54–63 | blank … `filterRow->addSpacing(6);` | Alerts panel, filter row, and the title.
| 64–75 | `statusFilter_ = ...` … `alertsLay->addLayout(filterRow);` | Status and severity filter combos, the "Priority order" checkbox (checked, tooltip naming the insertion-sort key), the row assembly and a stretch.
| 76–87 | `table_ = Ui::makeTable(...)` … `alertsLay->addWidget(table_, 1);` | Eight-column alert table: id/severity/source/event/time/status/analyst content-sized, rule stretched, 30 px rows.
| 88–94 | `QObject::connect(statusFilter_, ...` … `left->addWidget(alertsPanel, 1);` | Every filter, sort toggle and table selection change rebuilds or updates the view; the panel takes the left column.
| 95–102 | blank … `histLay->addWidget(historyTitle_);` | History panel and its title.
| 103–110 | `historyList_ = new QListWidget();` … `left->addWidget(histPanel);` | History list configured for long lines: mono 8 pt, word wrap, no horizontal scrollbar, bounded height.
| 111–118 | blank … | Adds the left column to the split, then starts the right column with the `IncidentCard`.
| 119–126 | blank … `sgrid->setVerticalSpacing(8);` | Status panel and its grid.
| 127–135 | `btnInvestigating_ = ...` … `statusLay->addLayout(sgrid);` | Four workflow buttons in a 2×2 grid (Investigating, Resolve, False Positive, Reopen).
| 136–139 | blank … `right->addWidget(statusPanel);` | Hint text explaining the 15-minute clock advance and history entry, and the panel added to the column.
| 140–143 | `QObject::connect(btnInvestigating_, ...` … `});` | Each button calls `changeStatus` with its target status.
| 144–154 | blank … `right->addWidget(escPanel);` | Escalation panel: title, summary label and a button to open the notifications dialog.
| 155–157 | blank … `});` | Stretch, and the escalation dialog connection.
| 158–163 | blank … `root->addLayout(body, 1);` | Fixed-width right column (366 px), added to the split, split added to root.
| 164–167 | blank … `}` | Initial header/card update.
| 168–173 | blank … `}` | `selectedAlertIndex`: maps the stored id back to an alert index (or `-1`).
| 174–182 | blank … `}` | `onSelectionChanged`: reads the current row, maps it through `rowToAlert_`, stores the alert id and refreshes the card.
| 183–196 | blank … `}` | `updateCard`: shows the alert or a placeholder, and enables/disables the four status buttons depending on whether anything is selected.
| 197–210 | blank … `}` | `selectAlertRow`: finds the row for an alert id, selects and scrolls to it with signals blocked (to avoid recursive selection handling), stores the id and updates the card.
| 211–269 | blank … `}` | `fillTable`: converts the filter combos to predicates, chooses the row order (insertion-sorted priority order or plain array order), filters, then rebuilds the table inside a `QSignalBlocker` with styled severity/status cells. Afterwards it restores the selection by id (falling back to the first row) and updates the card.
| 270–295 | blank … `}` | `updateHeader`: status counts for the summary line (alerts, open in PQ, investigating, closed, simulated clock), then unresolved/High-Critical counts for the escalation summary.
| 296–313 | blank … `}` | `updateHistory`: walks the history stack top-first, formatting each entry (action, alert, status transition, analyst transition, resolved-time change, time) and shows an explanatory placeholder when empty.
| 314–315 | blank … `// ---------------- actions ----------------` | Separator.
| 316–336 | blank … `}` | `peekNext`: reads the heap top, stores it as the selection, clears both filters (blocking their signals), rebuilds the table, selects the row and toasts the alert summary.
| 337–354 | blank … `}` | `processNext`: guards the empty cases, pops the top Open alert (assigning an analyst), selects it, toasts the assignment and refreshes all pages.
| 355–364 | blank … `}` | `undoLast`: pops the history stack through the core, toasts the outcome and refreshes.
| 365–392 | blank … `}` | `changeStatus`: requires a selection, records the old status, calls the core update and explains failures (no-op vs. generic). On success it toasts the new status with resolved minute / analyst, refreshes and reselects.
| 393–433 | blank … `}` | `showEscalations`: modal dialog listing every unresolved alert, prefixing High/Critical ones with an escalation marker and including time/status/analyst or source/status, plus a header summary, a read-only mono text box and a Close button box.
| 434–440 | blank … `}` | `refresh`: drops a stale selected id, then updates the header, table and history.

### Notes for `AlertsPage.cpp`

- The table is a **view** of the alert array: sorting uses the insertion-sort helper, and `rowToAlert_` is rebuilt on every fill.
- Filters are applied in the fill, not by hiding rows, so the row mapping stays simple.
- Every state change goes through the core workflow (`processNextAlert`, `updateAlertStatus`, `undoLastAlertAction`), which is what keeps the history stack, heap and simulated clock consistent across pages.
- `QSignalBlocker` is used in three places to prevent feedback loops while programmatically changing widgets.

## `gui/src/pages/InvestigationPage.h` — investigation workbench API (80 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef INVESTIGATION_PAGE_H` … | Include guard. |
| 3–15 | `#include <QWidget>` … `class QTableWidget;` | Base, shared context and forward declarations.
| 16–22 | blank … `void refresh();` | Comment, class declaration, constructor and refresh.
| 23–24 | blank … `private:` | Private section.
| 25–28 | `QWidget *buildIpTab();` … `QWidget *buildReportsTab();` | One builder per tab, each returning the finished tab widget.
| 29–39 | blank … `void fillAlertTable(const QString &ip);` | The tab actions: searches, neighbours, path trace, timeline/volume loads, report generation and the two table fillers.
| 40–42 | blank … `QTabWidget *tabs_ = nullptr;` | The context and the tab container.
| 43–49 | blank … `QTableWidget *ipAlertsTable_ = nullptr;` | IP-activity tab widgets: IP input, summary, linked-alerts title and the two tables.
| 50–59 | blank … `QPlainTextEdit *deviceOutput_ = nullptr;` | Trie/device tab widgets: prefix input, trie stats, prefix summary and list, three device combos and the output box.
| 60–64 | blank … | Timeline tab summary and table.
| 65–69 | blank … | Reports tab: volume summary/table, report IP input and result label.
| 70–80 | blank … `#endif` | Remembered last IP/prefix, "has searched" flags, loaded flags and an auto-run flag used by `refresh`, then the guard.

### Notes for `InvestigationPage.h`

- The flags let `refresh()` re-run only the views the user has actually used, and auto-run the default IP search once.
- Each tab builder owns its widgets and wires its own buttons, keeping the constructor trivial.

## `gui/src/pages/InvestigationPage.cpp` — investigation workbench (604 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–16 | `#include "InvestigationPage.h"` … `#include <QVBoxLayout>` | Own header and the Qt classes used.
| 17–29 | blank … `}` | Constructor: root layout and a tab widget with the four tabs, each built by its builder method.
| 30–36 | blank … `lay->setSpacing(10);` | IP tab: layout with margins.
| 37–63 | blank … `lay->addLayout(row);` | Search row: "Source IP" title, mono IP edit pre-filled with `203.0.113.66`, the hash-search button, and four quick-pick chips whose lambdas fill the edit and search.
| 64–67 | blank … `lay->addWidget(ipSummary_);` | Summary label explaining what the search shows.
| 68–70 | blank … `split->setSpacing(12);` | Horizontal split for the events and alerts panels.
| 71–86 | blank … `split->addWidget(eventsPanel, 1);` | Events panel: title and a seven-column table (time, id, type, severity, source, destination, service) with the IP columns stretched.
| 87–106 | blank … `lay->addLayout(split, 1);` | Alerts panel (350–400 px): title, a five-column table (#, severity, rule, status, analyst), and the split added to the tab.
| 107–110 | blank … `}` | Connects the search button and Enter to `searchIp` and returns the tab.
| 111–124 | blank … `tLay->addWidget(Ui::makeSectionTitle(...));` | Trie/device tab start: horizontal layout, trie panel, title.
| 125–152 | blank … `tLay->addLayout(chips);` | Trie stats label, prefix input (default `10.0.1.`), search button, and four prefix chips.
| 153–164 | blank … `});` | Prefix summary, the result list (mono 9 pt), an explanatory note, the panel added, and the search connections.
| 165–191 | blank … `dLay->addLayout(form);` | Device panel: title and a grid with the neighbour combo + button, and from/to combos + Dijkstra button.
| 192–210 | blank … `lay->setSpacing(10);` | Output box (read-only, mono, placeholder), added with the panel to the tab, button connections, return, and the start of the timeline tab (head layout, load button, summary).
| 211–230 | blank … `}` | Timeline tab: summary next to the button, a seven-column table configured like the IP events table, the load connection and return.
| 231–238 | blank … `lay->setSpacing(12);` | Reports tab start: horizontal layout and split.
| 239–258 | blank … `});` | Ranking panel: header with title and Recalculate button, explanatory summary, four-column volume table (#, device, events, share), added with stretch 3, and the reload connection.
| 259–268 | blank … `pLay->addWidget(desc);` | Report panel (360–420 px): title and description of what the incident report contains.
| 269–276 | blank … `pLay->addLayout(ipRow);` | IP input (mono, default 203.0.113.66), Generate button and their row.
| 277–288 | blank … `}` | Result label (wrapped, selectable, framed mono), a stretch, the panel added with stretch 2, the two connections and return.
| 289–308 | blank … `}` | Helpers section and `fillEventTable`: fills a seven-column event table from indices, with styled severity and a dash for empty services, then scrolls to the top.
| 309–334 | blank … `}` | `fillAlertTable`: one row per alert whose source is the IP (#, severity, compact rule code with the full name as tooltip, status, analyst) and the title count.
| 335–350 | blank … `}` | `fillCombos`: local lambda preserving each combo's current (or preferred) choice while refilling from `devices[]`; applied to neighbours, path from and path to.
| 351–397 | blank … `}` | `searchIp`: validates input, handles no events / no index, remembers the IP, looks it up, handles an unknown IP, collects its events chronologically, fills both tables, and writes a summary with suspicious/trie verdicts plus a toast.
| 398–433 | blank … `}` | `searchPrefix`: validates, guards the empty trie, walks the trie for the prefix, lists each matching IP with its hash event and alert counts, annotates indicator matches and toasts the total.
| 434–463 | blank … `}` | `showNeighbors`: prints the device's header, adjacency list (neighbour id, type, latency, link and neighbour state) and how many events mention the device into the output box.
| 464–496 | blank … `}` | `tracePath`: resolves both devices, runs Dijkstra, prints the settled nodes with distances, and either the shortest path with latency or a no-path message (plus a toast).
| 497–516 | blank … `}` | `loadTimeline`: guards the empty AVL, collects the suspicious timeline, fills the table, writes a summary and toasts when announcing.
| 517–535 | blank … `}` | `loadVolumes`: ranks devices by event volume (quick sort), fills the table with rank, name (accented top three), count and percentage share, and updates the summary with the total.
| 536–560 | blank … `}` | `generateReport`: validates the IP, writes the report through the core, reports write failures, and on success fills the result label (file, events, alerts, trie verdict) and toasts.
| 561–604 | blank … `}` | `refresh`: rebuilds combos and trie stats; with no events it resets every view and flag; otherwise it auto-runs the default IP search once, re-runs previous searches and timeline/volume loads, and notes the "generated but not indexed" state.

### Notes for `InvestigationPage.cpp`

- Each tab is self-contained: builder method + its own widgets + its own connections.
- Searches remember their last input so a global refresh restores the user's view without repeating toasts (`announce = false`).
- The page is a thin presentation layer over the core queries (`collectEventsForIp`, `triePrefixSearch`, `graphDijkstra`, `collectSuspiciousTimeline`, `rankDeviceVolumes`, `writeIncidentReport`).
- Every input is validated before touching the core, and every empty-index state has an explicit message instead of a crash.
