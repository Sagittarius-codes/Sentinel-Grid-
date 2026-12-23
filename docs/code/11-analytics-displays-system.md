> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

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

## `gui/src/pages/DisplaysPage.h` — trace replay API (72 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–8 | `#ifndef DISPLAYS_PAGE_H` … `#include "TraceCollector.h"` | Include guard, Qt base, `<vector>` and the shared context/trace model.
| 9–18 | `class QCheckBox;` … | Forward declarations of every Qt widget used plus a blank separator.
| 19–26 | `// "Displays": ...` … `void refresh();` | Class comment (a session is one operation; the page lists them, draws the active step and keeps a step table), declaration, constructor and refresh.
| 27–28 | blank … `private:` | Private section.
| 29–42 | `QString sessionKey(...)` … `void syncRecordingCheck();` | Helpers: build a stable identity key, rebuild the list, select a session, fill the step table, move to a step, refresh step UI, play/pause, stop, advance, slider/row handlers, speed, clear, sync the checkbox.
| 43–48 | blank … `QVector<int> visibleSessions_;` | Context, the snapshot of sessions, their keys, and the row→session and visible-session maps.
| 49–65 | blank … `QTimer *timer_ = nullptr;` | All widgets: session list, filter, record checkbox, count/title/detail labels, canvas, step detail, play/prev/next buttons, slider, step label, speed combo, step table and replay timer.
| 66–72 | blank … `#endif` | Current session index, current step and an "updating UI" re-entrancy flag; then the guard.

### Notes for `DisplaysPage.h`

- `sessions_` is a value snapshot; the canvas gets a copy, so later collector activity cannot mutate what is being replayed.
- The `updatingUi_` flag prevents programmatic widget changes from being interpreted as user input.

## `gui/src/pages/DisplaysPage.cpp` — trace replay page (453 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–16 | `#include "DisplaysPage.h"` … `#include <QVBoxLayout>` | Own header, the canvas widget and Qt classes.
| 17–21 | blank … | Constructor and root layout.
| 22–31 | blank … `barLay->addStretch(1);` | Toolbar: title, explanatory subtitle, stretch.
| 32–46 | blank … `root->addWidget(bar);` | Count label, structure filter (all + eleven structure names, with tooltip), Record-traces checkbox (tooltip explaining the sink), Clear-recordings danger button, their assembly and the toolbar added.
| 47–59 | blank … `});` | Connections: filter rebuilds the list; the record checkbox toggles the collector, toasts the new state, re-syncs and refreshes (ignoring programmatic changes); clear empties recordings.
| 60–63 | blank … `body->setSpacing(12);` | Body split layout.
| 64–86 | blank … `});` | Left session list: panel constrained to 268–318 px, title, hint, a mono list, added to the split, and a selection handler that maps the row to a session and selects it (guarding programmatic changes).
| 87–90 | blank … `right->setSpacing(10);` | Right column.
| 91–102 | blank … `canvasLay->addLayout(canvasHead);` | Canvas panel: header with the session title and detail label.
| 103–106 | blank … `canvasLay->addWidget(canvas_, 1);` | The `TraceCanvas` with a 228 px minimum.
| 107–114 | blank … `right->addWidget(canvasPanel, 3);` | Step detail label (wrapped, mono, framed) and the canvas panel added with stretch 3.
| 115–120 | blank … `ctrlLay->setSpacing(8);` | Replay-control bar and layout.
| 121–135 | `prevBtn_ = ...` … `speedCombo_->setToolTip(...);` | Prev/Play/Next buttons, the horizontal slider (range 0..0 initially), the step label (mono, centred, min width), and the speed combo (0.5×–4×, default 1×).
| 136–142 | `ctrlLay->addWidget(prevBtn_);` … `right->addWidget(ctrlBar);` | Adds all controls to the bar (slider stretched) and the bar to the column.
| 143–149 | `QObject::connect(prevBtn_, ...` … `});` | Prev moves back one step, Next forward one step (both stopping playback first), Play toggles playback.
| 150–156 | `QObject::connect(slider_, ...` … `});` | Slider moves stop playback and jump to the step (unless programmatic); speed changes apply the new interval.
| 157–160 | blank … `});` | Replay timer (750 ms default) connected to `advanceReplay`.
| 161–171 | blank … `stepsLay->addLayout(stepsHead);` | Steps panel: title, hint and header layout.
| 172–184 | `stepsTable_ = Ui::makeTable(...)` … `right->addWidget(stepsPanel, 2);` | Five-column step table (#, action, label, index, value) with compact rows, stretched label and fixed 70 px numeric columns; added with stretch 2.
| 185–191 | `QObject::connect(stepsTable_, ...` … `}` | Row clicks jump to a step; the page ends by syncing the recording checkbox.
| 192–193 | blank … `// helpers` | Separator.
| 194–204 | `QString DisplaysPage::sessionKey(...)` … `}` | Builds a stable key from structure, operation, step count, dropped count, and the first/last action+label. Used to detect whether the list actually changed and to preserve the selection across rebuilds.
| 205–210 | blank … `}` | `syncRecordingCheck`: sets the checkbox from the collector under the guard flag.
| 211–217 | blank … `}` | `applySpeed`: maps the combo index to 1500/750/380/170 ms and clamps invalid indices to 1×.
| 218–292 | blank … `}` | `rebuildSessionList`: snapshots the collector, computes keys, remembers the previous selection and filter, rebuilds the list newest-first (row→session maps) only when something changed, restores the selection by index or key or falls back to the newest, and either selects it or clears every dependent widget. Finally it updates the count label and the button enabled states.
| 293–316 | blank … `}` | `selectSession`: validates, copies the session into the canvas if it changed, updates title/detail, fills the step table, stops playback, clamps the target step, sets the slider range/value under the guard, and applies the step.
| 317–331 | blank … `}` | `populateSteps`: clears and refills the step table from the session's records (number, action, label, index, value).
| 332–346 | blank … `}` | `setStepIndex`: clamps to `[0, count-1]`, stores the step, forwards it to the canvas and refreshes the UI (empty sessions handled separately).
| 347–395 | `void DisplaysPage::updateStepUi()` … `}` | Updates the step counter, slider (guarded), the rich step-detail line (structure.operation, action, label, index, value, previous step), emphasises the active row by colour and bold, selects and scrolls to it, and updates the play/prev/next enabled states and the play button caption (▶ Play / ⏸ Pause).
| 396–409 | blank … `}` | `togglePlay`: ignores empty sessions, stops when playing, otherwise rewinds to 0 if at the end, marks the canvas playing, applies the speed, starts the timer and refreshes the UI.
| 410–415 | blank … `}` | `stopPlay`: stops the timer, clears the canvas playing flag and resets the button caption.
| 416–425 | blank … `}` | `advanceReplay`: stops at the end, otherwise advances one step.
| 426–431 | blank … `}` | `onSliderMoved`: ignores programmatic moves, stops playback and jumps to the position.
| 432–437 | blank … `}` | `onStepRowClicked`: validates the row, stops playback and jumps to that step.
| 438–447 | blank … `}` | `clearRecordings`: stops playback, clears the collector, resets the selection/canvas, toasts and refreshes.
| 448–453 | blank … `}` | `refresh`: syncs the record checkbox state and rebuilds the session list.

### Notes for `DisplaysPage.cpp`

- The page never touches the core directly: it only reads the `TraceCollector` snapshot, so it works identically whatever operation was recorded.
- Keying sessions by content (not position) keeps the selection stable while new traces keep arriving and the list is trimmed.
- Playback is a `QTimer` plus a clamped step index; all controls funnel into `setStepIndex`, so canvas, slider, table and label can never disagree.
- `updatingUi_` prevents the classic feedback loop between slider, table selection and user input.

## `gui/src/pages/SystemPage.h` — system page API (38 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef SYSTEM_PAGE_H` … | Include guard. |
| 3–10 | `#include <QWidget>` … `class QCheckBox;` | Base, shared context and forward declarations.
| 11–17 | blank … `void refresh();` | Comment, class declaration, constructor and refresh.
| 18–19 | blank … `private:` | Private section.
| 20–26 | `void saveState();` … `void syncToggles();` | Actions: save, load, full reset, topology-only reset, file table, diagnostics and toggle synchronisation.
| 27–35 | blank … `QLabel *dataNote_ = nullptr;` | Context and every widget the page updates: status banner, two tables, log box, two checkboxes, the data notice.
| 36–38 | `};` … `#endif` | Ends the class and guard.

### Notes for `SystemPage.h`

- The page owns no model state: everything it shows is read from core globals on refresh.
- Checkbox state is synchronised from the collector/verbose flags, never assumed.

## `gui/src/pages/SystemPage.cpp` — persistence and diagnostics (311 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–17 | `#include "SystemPage.h"` … `#include <QVBoxLayout>` | Own header, the trace collector, and Qt classes (file info, date/time, tables, log box…).
| 18–29 | blank … `}` | `fileStateText`: returns "missing" (size −1) for absent files, otherwise a "present · N bytes · modified HH:MM:SS" string and the real size through the output reference.
| 30–34 | blank … `root->setSpacing(12);` | Constructor and root layout.
| 35–41 | blank … `barLay->setSpacing(8);` | Toolbar panel with title.
| 42–50 | `QLabel *sub = ...` … `resetBtn->setToolTip(...);` | Subtitle, stretch, and Save/Load/Reset buttons with tooltips naming the core functions they call.
| 51–58 | blank … `});` | Adds the buttons, the toolbar, and connects all three to their actions.
| 59–64 | blank … `root->addWidget(statusBanner_);` | Status banner: wrapped, selectable, styled, initially "no action yet".
| 65–72 | blank … `left->setSpacing(12);` | Body split and left column.
| 73–78 | blank … `filesLay->setSpacing(7);` | Files panel and layout.
| 79–83 | blank … `filesLay->addLayout(filesHead);` | Files header with title, stretch and the refresh-status button.
| 84–89 | blank … `filesLay->addWidget(filesTable_, 1);` | Three-column file table (file, contents, status), file names content-sized, contents stretched.
| 90–94 | blank … `left->addWidget(filesPanel, 3);` | Footnote about the on-demand reports and the panel added with stretch 3.
| 95–98 | blank … `});` | Refresh button re-reads the files and toasts.
| 99–104 | blank … `logLay->addWidget(Ui::makeSectionTitle(...));` | Log panel and title.
| 105–112 | blank … `left->addWidget(logPanel, 2);` | Read-only mono log box (bounded height, placeholder) and the panel added with stretch 2.
| 113–118 | blank … `right->setSpacing(12);` | Left column added to the split (stretch 3), then the right column.
| 119–123 | blank … `diagLay->addWidget(Ui::makeSectionTitle(...));` | Diagnostics panel and title.
| 124–129 | blank … `right->addWidget(diagPanel, 3);` | Two-column diagnostics table (component stretched, value sized to content).
| 130–135 | blank … `optionsLay->addWidget(Ui::makeSectionTitle(...));` | Options panel and title.
| 136–141 | blank … `optionsLay->addWidget(recordCheck_);` | Verbose-trace and record-traces checkboxes with explanatory tooltips, added to the panel.
| 142–148 | blank … `right->addWidget(optionsPanel, 2);` | "Rebuild all indexes" and "Restore default topology only" buttons with tooltips, and the panel added with stretch 2.
| 149–166 | blank … `right->addWidget(notePanel, 0);` | Data-notice panel: rich-text explanation of the simulation, the seed, and the fact that the GUI shares the unchanged Phase 1 core.
| 167–170 | blank … `root->addLayout(body, 1);` | Right column added to the split (stretch 2) and the split to the root.
| 171–175 | blank … `});` | Verbose checkbox: ignores synchronisation changes (via a dynamic property), calls `setTraceVerbose` and toasts.
| 176–180 | blank … `});` | Record checkbox: same pattern for `TraceCollector::setRecording`.
| 181–188 | blank … `});` | Rebuild button: calls the core rebuild, writes a summary to the banner and log, toasts and refreshes all pages.
| 189–196 | blank … `});` | Restore-topology button: calls `initTopology`, reports device/online counts, logs, toasts and refreshes.
| 197 | `}` | Ends the constructor.
| 198–209 | blank … `}` | `saveState`: calls `saveAll`, shows SAVE OK/FAILED plus the core message in the banner, appends a timestamped log line, toasts with matching styling and refreshes the file/diagnostic tables.
| 210–221 | blank … `}` | `loadState`: the same for `loadAll`, additionally refreshing all pages only when the load succeeded.
| 222–235 | blank … `}` | `resetEverything`: clears events, queue, hash, AVL and observed-IP trie, restores the topology and detection defaults, and reports/logs/toasts/refreshes. Clearing the indexes explicitly avoids stale entries from an earlier run.
| 236–237 | blank … `// refresh` | Separator.
| 238–261 | `void SystemPage::refreshFiles() {` … `}` | Describes the six persistence files in a static table, then for each one queries the working directory, fills the name/contents/status columns, and colours the status green when present or amber when missing.
| 262–297 | `void SystemPage::refreshDiagnostics() {` … `}` | Builds a key/value list covering topology and links (counting cut links), event slots, queue, hash distribution, AVL nodes/height/root, both tries, alerts/queue/suppressed, analyst ring, history, simulated clock, the trace collector's session/record/recording state, and the working directory; then fills the table.
| 298–305 | `void SystemPage::syncToggles() {` … `}` | Sets a `syncing` property around programmatic checkbox updates so their handlers ignore them, and reads the recording flag from the collector.
| 306–311 | blank … `}` | `refresh`: sync toggles, then the file table and diagnostics.

### Notes for `SystemPage.cpp`

- Every action follows the same pattern: call the core, display its exact message, append a timestamped log entry, toast, then refresh the dependent tables.
- The `syncing` dynamic property is the Q_OBJECT-free equivalent of `QSignalBlocker` for these two checkboxes.
- "Reset all state" clears the derived indexes **before** reinitialising, which is what keeps the diagnostics honest after a reset.
- The data notice is the page-level reminder that nothing here touches a real system.
