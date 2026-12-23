> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

# Chapter 06 — Shared GUI Infrastructure

This chapter covers the three utility layers every page builds on: `UiCommon` (palette, labels,
styles, widget factories, shared callbacks), `GraphLayout` (fixed topology coordinates) and
`TraceCollector` (the trace sink that feeds the Displays page). The GUI layer is ordinary C++ and
may use the STL and Qt freely; only the core is restricted. Line numbers are 1-based and match the
committed files.

## `gui/src/UiCommon.h` — shared GUI API (91 lines)

Declares the `Ui` namespace: the `AppContext` callback bundle passed to every page, a palette
namespace, label/format helpers, font helpers, and widget/table factories.

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef UI_COMMON_H` … | Include guard. |
| 3–9 | `#include <QColor>` … `#include "monitor.h"` | Qt value types, `<functional>` for the callback members, `<string>` for the core conversion helpers, and the core header for the enums/constants used in signatures. |
| 10–17 | blank … `class QVBoxLayout;` | Forward declarations of Qt widget types used only as pointers/references, keeping compile times down. |
| 18–21 | `namespace Ui {` … | Opens the namespace with a comment. |
| 22–38 | `namespace Color {` … `}` | The dark SOC palette as inline functions: background shades, panel/border/text/muted, and the semantic accent, cyan, green, amber, orange, red, rose, purple and blue used for severities, statuses and device types. Functions avoid per-translation-unit static-initialisation issues. |
| 39–42 | blank … `struct AppContext {` | Comment and declaration of the callback bundle.
| 43–49 | `std::function<void()> refreshAll;` … `};` | Seven callbacks: refresh all pages, show a toast (message + kind), navigate to a page, generate events, process the queue, run detection, save state. Pages call these instead of knowing about `MainWindow`.
| 50–52 | blank … `// Conversions and labels.` | Section marker. |
| 53–64 | `QString qs(const std::string &s);` … `QString colorName(const QColor &c);` | Conversions from core strings, time formatting (`D# HH:MM`), human-readable names for severities/statuses/types/rules/analysts/events, and the colour lookups that map core enums to palette colours. |
| 65–68 | blank … `QString appStyleSheet();` | Font loading (bundled resources), the global QSS string and the two family names used across the UI. |
| 69–70 | `QString monoFamily();` … | Monospaced family accessor. |
| 71–74 | blank … `QFrame *makePanel(...)` | Widget factory section: panels, section titles and muted text. |
| 75–80 | `QLabel *makeBadgeLabel(...)` … `QTableWidget *makeTable(const QStringList &headers);` | Remaining factories: coloured badge, primary/ghost/danger buttons and a preconfigured table.
| 81–84 | blank … `void configureTable(QTableWidget *table);` | Table helper section. |
| 85–87 | `void styleSeverityCell(...)` … `void setRowHeightCompact(...)` | Cell styling and compact row heights. |
| 88–91 | blank … `#endif` | Closes the namespace and guard.

### Notes for `gui/src/UiCommon.h`

- `AppContext` is the only coupling between pages and the shell; it is copied by value into each page.
- Colour functions are `inline` in a namespace, so every translation unit gets the same definitions without linker clashes.
- `monitor.h` is included because the helpers take core enum values and read core globals.

## `gui/src/UiCommon.cpp` — shared GUI implementation (310 lines)

Implements the conversions, the global stylesheet (one raw string with selectors per widget type and object name) and the widget/table factories.

| Lines | Code | Explanation |
|---|---|---|
| 1–11 | `#include "UiCommon.h"` … `#include <QTableWidgetItem>` | Own header plus the Qt classes it instantiates.
| 12–16 | `namespace Ui {` … `}` | Opens the namespace and implements `qs` as `QString::fromStdString` (UTF-8 by default in Qt 6).
| 17–25 | blank … `}` | `formatTime`: clamps negatives, computes 1-based day and minute-of-day, zero-pads hours/minutes and returns `D# HH:MM`; mirrors the console formatter.
| 26–29 | blank … `}` | `formatShortTime` delegates to `formatTime` (one place to change the format).
| 30–33 | blank … `}` | `severityText` wraps the core `severityName`.
| 34–37 | blank … `}` | `alertStatusText` wraps `alertStatusName`.
| 38–41 | blank … `}` | `deviceTypeText` wraps `deviceTypeName`.
| 42–46 | blank … `}` | `ruleName` maps a 1-based rule id to `rules[id-1].name`, with a fallback for corrupted ids.
| 47–51 | blank … `}` | `analystLabel` maps an index to the analyst name, `Unassigned` for `-1`/out of range.
| 52–55 | blank … `}` | `eventTypeLabel` wraps `eventTypeName`.
| 56–65 | blank … `}` | `severityColor` maps Low→green, Medium→amber, High→orange, Critical→rose, default muted. The switch order is reversed on purpose to read worst-first.
| 66–75 | blank … `}` | `statusColor`: Open→red, Investigating→accent, Resolved→green, False Positive→muted.
| 76–85 | blank … `}` | `deviceColor` per device type (router accent, switch purple, workstation blue, server green).
| 86–89 | blank … `}` | `colorName` returns the `#rrggbb` string for stylesheet interpolation.
| 90–108 | blank … `}` | `loadBundledFonts`: registers the eight embedded font files with `QFontDatabase` and returns whether at least one loaded. Best-effort by design.
| 109–112 | blank … `}` | `monoFamily` returns "JetBrains Mono".
| 113–116 | blank … `}` | `sansFamily` returns "Inter".
| 117–119 | blank … `return QStringLiteral(R"QSS(` | `appStyleSheet` returns one raw string literal (delimiter `QSS` so CSS braces need no escaping) starting with the window background.
| 120–122 | `QMainWindow, QDialog { ... }` … `QToolTip { ... }` | Base colours for windows, all widgets (text colour, Inter 13 px) and tooltips.
| 123–129 | `QFrame#sidebar` … `QFrame#toast` | Object-name selectors for the structural frames: sidebar, top bar, generic panel, KPI card, incident card and toast, each with the dark panel colour, border and radius.
| 130–144 | `QLabel#brandTitle` … `QLabel#legendDot` | Typography per label role: brand title/tag, page title/subtitle, section title, muted text, monospace, sidebar footer, KPI title/value/subtitle, toast label and legend dots.
| 145–161 | `QPushButton { ... }` … `QPushButton#chipBtn:hover` | Button styling: base/hover/pressed/disabled plus named variants `primaryBtn` (cyan), `dangerBtn` (red), `ghostBtn` (transparent), `navBtn` (flat, checked state highlighted) and `chipBtn` (pill).
| 162–166 | `QLineEdit, QSpinBox, QComboBox { ... }` … `QSpinBox::down-button` | Input fields (dark, rounded, focus border), disabled state, combo popup view and spin-box buttons.
| 167–170 | `QCheckBox { ... }` … | Checkbox spacing and a custom rounded indicator with a checked fill.
| 171–175 | `QTableWidget { ... }` … `QTableCornerButton::section` | Tables: alternating rows, rounded border, gridline colour, selection colours, header section styling and the corner button.
| 176–180 | `QListWidget { ... }` … | Lists with item padding, selected and hover states (used by the Displays session list and Detection indicator list).
| 181–182 | `QPlainTextEdit, QTextEdit { ... }` | Monospaced text areas (paths, reports, logs).
| 183–194 | `QScrollArea { ... }` … `QScrollBar::sub-page:horizontal` | Scroll areas and fully custom slim vertical/horizontal scrollbars without arrow buttons.
| 195–198 | `QSlider::groove:horizontal` … | Slider groove, handle and filled sub-page (used by the Displays replay slider).
| 199–204 | `QMenu { ... }` … | Menus and the status bar.
| 205–209 | `QTabWidget::pane { ... }` … | Tab widget frame and tab states (used by Topology and Investigation).
| 210–216 | `QDialog { ... }` … `)QSS");` | Dialogs, message boxes, group boxes and the end of the raw string.
| 217 | `}` | Ends `appStyleSheet`.
| 218–223 | blank … `}` | `makePanel`: a `QFrame` with the given object name (default `panel`), so QSS decides the look.
| 224–229 | blank … `}` | `makeSectionTitle`: label with object name `sectionTitle`.
| 230–236 | blank … `}` | `makeMuted`: muted label with word wrap enabled.
| 237–244 | blank … `}` | `makeBadgeLabel`: pill label whose background is a darkened and text a lightened version of the given colour, centred.
| 245–251 | blank … `}` | `makePrimaryButton`: `primaryBtn` object name plus a pointing-hand cursor.
| 252–258 | blank … `}` | `makeGhostButton`: `ghostBtn` variant.
| 259–265 | blank … `}` | `makeDangerButton`: `dangerBtn` variant.
| 266–279 | blank … `}` | `configureTable`: alternating rows, row selection, single selection, read-only, no grid, hidden vertical header with 34 px rows, no stretch-last-section, no focus, no word wrap — the standard look of every table in the app.
| 280–286 | blank … `}` | `makeTable`: creates a 0-row table with the given headers and applies `configureTable`.
| 287–293 | blank … `}` | `cell`: creates a table item, optionally with the monospace font, and applies alignment (default 0 = left/vertically centred as Qt interprets it).
| 294–299 | blank … `}` | `styleSeverityCell`: colours the text by severity and makes it DemiBold.
| 300–304 | blank … `}` | `styleStatusCell`: same for alert statuses.
| 305–308 | blank … `}` | `setRowHeightCompact`: sets the default vertical section size.
| 309–310 | blank … `} // namespace Ui` | Closes the namespace.

### Notes for `gui/src/UiCommon.cpp`

- The stylesheet uses object names (`#panel`, `#navBtn`, …) rather than inline styles, so pages just set an object name to get the theme.
- Colour helpers return `QColor` so callers can either paint with it (custom widgets) or `.name()` it into QSS.
- `configureTable` is deliberately opinionated; every page table inherits the same interaction model.
- The file uses Qt/STL freely because it is part of the GUI layer, not the restricted core.

## `gui/src/GraphLayout.h` — topology coordinate API (17 lines)

Small namespace shared by `TopologyMap` and `TraceCanvas` for consistent node placement.

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef GRAPH_LAYOUT_H` … | Include guard. |
| 3–8 | `#include <QPointF>` … `// Normalized node positions (0..1) shared by TopologyMap and TraceCanvas.` | Qt point/vector types, `<string>` for ids, and a comment documenting that positions are normalised (0..1), so widgets can scale them to any canvas size. |
| 9–13 | `namespace GraphLayout {` … | The API: position for one device (index, id, type, total), positions for all devices, and whether an id has a fixed spot. |
| 14–17 | blank … `#endif` | Closes the namespace and the guard.

### Notes for `gui/src/GraphLayout.h`

- Normalised coordinates make the layout resolution-independent.
- `hasFixedPosition` lets the map distinguish seeded devices from user-added ones.

## `gui/src/GraphLayout.cpp` — fixed and fallback positions (65 lines)

Seeded devices get hand-placed coordinates that mirror the network's logical tiers (core at the top, switches below, workstations in a row, servers at the bottom). Runtime-added devices are arranged along a lower band.

| Lines | Code | Explanation |
|---|---|---|
| 1–4 | `#include "GraphLayout.h"` … `namespace GraphLayout {` | Includes the core header (for `devices[]`/`deviceCount`) and opens the namespace. |
| 5–11 | blank … | `FixedSpot` holds an id and normalised x/y; blank separator before the table. |
| 12–30 | `static const FixedSpot FIXED[] = {` … `static const int FIXED_COUNT = ...` | Hand-tuned positions for all 16 seeded devices: core router top-centre, two edge switches at 0.30/0.70, workstations in a horizontal band, servers spread across the lower half. `FIXED_COUNT` is derived from the array size. |
| 31–37 | blank … `}` | `hasFixedPosition`: linear scan by id (16 entries, so no index needed). |
| 38–55 | `QPointF normalizedPosition(...)` … `}` | If the id is in the fixed table, return its spot. Otherwise compute a slot among the extras: count extras, find this device's ordinal among them, spread them evenly across x ∈ [0.30, 0.70] and alternate y between two rows so they do not overlap. `type` and `totalDevices` are unused (`Q_UNUSED` keeps the compiler quiet while the signature stays future-proof).
| 56–64 | blank … `}` | `positionsForDevices`: reserves, then appends one position per device in array order, so the result can be indexed by device index.
| 65 | `} // namespace GraphLayout` | Closes the namespace.

### Notes for `gui/src/GraphLayout.cpp`

- The table and the edge table in `initTopology` refer to the same seed indices, so the picture matches the graph.
- Extra devices always fit: the positions depend only on the ordinal among extras.
- `Q_UNUSED` documents deliberately unused parameters instead of deleting them from the API.

## `gui/src/TraceCollector.h` — trace session model (50 lines)

`TraceSession` is one replayable operation; `TraceCollector` is a singleton that installs itself as the global trace sink and groups incoming records into sessions for the Displays page.

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef TRACECOLLECTOR_H` … | Include guard. |
| 3–8 | `#include <QString>` … `#include "trace.h"` | Qt string, STL containers for steps and sessions (allowed in the GUI layer), and the core trace contract. |
| 9–18 | `// One replayable ...` … `};` | `TraceSession`: structure and operation names, the recorded steps, a count of steps dropped by the cap, and two display helpers (`title()` → `structure.operation`, `detail()` → "N steps (+M omitted)").
| 19–22 | `// Installs itself ...` … `class TraceCollector {` | Class comment: the core keeps calling `trace()` unchanged; this class groups records into sessions.
| 23–32 | `public:` … `}` | Public API: singleton accessor, recording switch and query, clear, snapshot (oldest→newest), and total record/session counts.
| 33–39 | `private:` … `void trimSessions();` | Private: default constructor, the static sink trampoline, the instance handler, step append and session trimming.
| 40–48 | `std::deque<TraceSession> sessions_;` … `static const size_t MAX_STEPS = 450;` | State: sessions in a deque (cheap pop_front when trimming), recording flag, whether a begin/end group is open, whether the last record was a loose one, total records, and the caps (260 sessions, 450 steps each) that bound memory for long 1,200-event runs.
| 49–50 | blank … `#endif` | Ends the class/guard.

### Notes for `gui/src/TraceCollector.h`

- The singleton is a function-local static, so it is constructed on first use and destroyed in reverse order at exit.
- The caps are the memory/visibility trade-off: enough history for the Displays list without unbounded growth.
- The header uses STL containers because it lives in the GUI layer.

## `gui/src/TraceCollector.cpp` — grouping trace records into sessions (102 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–5 | `#include "TraceCollector.h"` … `}` | `title()` concatenates structure and operation with a dot.
| 6–11 | blank … `}` | `detail()` builds the step summary and appends the omitted count when the cap dropped steps.
| 12–16 | blank … `}` | `instance()`: Meyers singleton.
| 17–20 | blank … `}` | `sink`: static trampoline matching the C function-pointer type; forwards to the singleton.
| 21–26 | blank … `}` | `setRecording`: stores the flag, installs or removes the sink (`NULL` clears it) and abandons any half-open session when turning off.
| 27–33 | blank … `}` | `clear`: empties sessions and resets all bookkeeping counters.
| 34–37 | blank … `}` | `snapshot`: copies the deque into a vector (oldest first) so pages can iterate while new traces keep arriving.
| 38–41 | blank … `}` | `trimSessions`: enforces `MAX_SESSIONS` from the front (dropping the oldest).
| 42–46 | blank … `}` | `appendStep`: appends a record while under `MAX_STEPS`, otherwise counts it as dropped.
| 47–55 | blank … | `handle` start: ignore everything when not recording, count the record, convert the three strings, and keep the action.
| 56–65 | `if (action == QLatin1String("begin")) {` … `}` | A `begin` opens a new session with the structure/operation, trims, and marks the group open. `QLatin1String` avoids a temporary `QString`.
| 66–76 | blank … `}` | An `end` closes the group; if the session has no steps it is popped, so begin/end-only operations never clutter the Displays list.
| 77–81 | blank … `}` | Records inside an open group are appended to the current session.
| 82–101 | blank … | Loose records (no begin/end around them, e.g. queue enqueues during generation) are grouped with the previous loose session when structure+operation match and it is not full; otherwise a new loose session starts and is trimmed.
| 102 | `}` | Ends `handle`.

### Notes for `TraceCollector.cpp`

- `TraceSink` is a plain function pointer, so the Qt class exposes a static trampoline instead of a capturing lambda.
- Dropped steps are counted rather than silently lost: the Displays list shows "(+N omitted)".
- Sessions are capped on both axes (count and steps), which bounds memory at roughly 260 × 450 records.
- Turning recording off detaches the sink from the core, returning tracing to its no-op state.
### Notes for `gui/src/TraceCollector.h` and `.cpp`

- Replay data is a value copy: `snapshot()` decouples the page from later mutations.
- Loose grouping exists because many trace calls happen outside `traceBegin`/`traceEnd` (for example during event generation).

