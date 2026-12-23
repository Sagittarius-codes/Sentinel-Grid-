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
