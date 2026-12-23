# Chapter 11 — Pages: Analytics, Displays and System

This chapter covers the reporting dashboard, the trace-replay page and the persistence/diagnostics page. Each is a plain `QWidget` built with `Ui::AppContext`, reading core globals and calling core functions. Line numbers are 1-based and match the committed files.

## `gui/src/pages/AnalyticsPage.h` — analytics page API (40 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef ANALYTICS_PAGE_H` … | Include guard. |
| 3–11 | `#include <QWidget>` … `class QTableWidget;` | Base, shared context and forward declarations. |
| 12–18 | blank … `void refresh();` | Comment, class declaration, constructor and refresh. |
| 19–22 | blank … `void writeWeekly();` | Private section and the two report actions. |
| 23–37 | blank … `QTableWidget *deviceTable_ = nullptr;` | Context plus every widget updated on refresh: day combo, report result label, four KPI cards, three charts, status summary, top-IP table/empty label and device table. |
| 38–40 | `};` … `#endif` | Ends the class and guard.

### Notes for `AnalyticsPage.h`

- Only widgets that change are stored; the page is otherwise stateless.
- Report actions are private because the buttons own the interaction.

## `gui/src/pages/AnalyticsPage.cpp` — analytics and reports (297 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–12 | `#include "AnalyticsPage.h"` … `#include <QVBoxLayout>` | Own header, both custom widgets and the Qt classes used. |
| 13–18 | blank … | Constructor and root layout.
| 19–27 | `// ---- reports toolbar ...` … `barLay->addWidget(barNote, 1);` | Reports toolbar: title, a non-wrapping muted note taking the stretch, so the controls stay right-aligned. |
| 28–33 | `dayCombo_ = ...` … | Day combo (Day 1..7), daily and weekly buttons with tooltips.
| 34–39 | `barLay->addWidget(dayCombo_);` … `});` | Adds the controls, the toolbar to the root, and connects both buttons.
| 40–46 | blank … `root->addWidget(reportResult_);` | Result label: wrapped, selectable, mono, framed, with an initial "nothing generated yet" message.
| 47–59 | blank … `root->addLayout(kpis);` | KPI row: total events, total alerts, high-risk alerts and average resolution.
| 60–63 | blank … `charts->setSpacing(14);` | Charts row.
| 64–77 | blank … `charts->addWidget(hourlyPanel, 3);` | Hourly-activity panel with header and a 170 px minimum chart, stretch 3.
| 78–90 | blank … `charts->addWidget(dailyPanel, 2);` | Events-per-day panel, stretch 2.
| 91–104 | blank … `root->addLayout(charts, 2);` | Alerts-by-rule panel, stretch 2, and the charts row added with vertical stretch 2.
| 105–108 | blank … `bottom->setSpacing(14);` | Rankings row.
| 109–127 | blank … `bottom->addWidget(ipsPanel, 1);` | Top-IP panel: header with an empty-state label, and a four-column table (rank, IP, alerts, share) with the IP column stretched.
| 128–147 | blank … `root->addLayout(bottom, 2);` | Device-volume panel: header with a status summary, the same four-column table, added to the row, and the row added to the root.
| 148–150 | blank … `// --------------------------------------------------------------- actions -----` | Ends the constructor and marks the actions section.
| 151–162 | `void AnalyticsPage::writeDaily() {` … `}` | Writes the selected day's report through the core, updating the result label and toasting either failure or the written file name and contents summary.
| 163–174 | blank … `}` | Same for the weekly report.
| 175–176 | blank … `// --------------------------------------------------------------- refresh -----` | Marks the refresh section.
| 177–185 | `void AnalyticsPage::refresh() {` … `}` | Reads severity counts and counts closed alerts with a valid resolved time.
| 186–191 | blank … | Events KPI: count, with a subtitle of devices, distinct timestamps and the hour span of the last event (or an empty hint).
| 192–195 | blank … | Alerts KPI: total and suppressed duplicates.
| 196–200 | blank … | High-risk KPI: High + Critical with the full severity breakdown.
| 201–209 | blank … | Average-resolution KPI: em dash when nothing closed, otherwise minutes plus closed/total and the simulated clock.
| 210–222 | blank … | Hourly chart: labels 0–23 and either empty data or the 24 activity buckets.
| 223–236 | blank … | Daily chart: per-day labels D1..D7 and counts computed by scanning the events inside each day's minute window.
| 237–247 | blank … | Rule chart: labels R1..R6 and per-rule alert counts (empty when no alerts).
| 248–257 | blank … | Status summary text: Open / Investigating / Resolved / False Positive counts.
| 258–276 | blank … | Top-IP table: cleared, then filled from the max-heap ranking with rank, IP, alert count and share of the total; the empty label is shown only with no alerts.
| 277–297 | blank … `}` | Device-volume table: cleared, then filled from the quick-sorted ranking with rank, device (top three accented), count and share.

### Notes for `AnalyticsPage.cpp`

- The page exercises four required structures at once: max heap (top IPs), quick sort (device volumes), insertion sort (elsewhere in the alert views) and the hourly aggregation.
- Every chart degrades to an empty data set rather than dividing by zero.
- Report buttons call the same writers as the console, so file formats are identical across phases.
