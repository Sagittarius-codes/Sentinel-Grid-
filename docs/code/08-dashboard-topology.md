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
