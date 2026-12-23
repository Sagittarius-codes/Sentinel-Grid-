> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

# Chapter 07 — Widgets: Badges and Cards

This chapter covers the small composite widgets used across the pages: `StatusBadge`, `KpiCard`
and `IncidentCard`. Together they define the visual language for statuses, headline metrics and
single-alert summaries. Line numbers are 1-based and match the committed files.

All three are plain `QWidget`/`QFrame` subclasses without `Q_OBJECT`: they expose ordinary member
functions and are styled through object names and small inline stylesheets.

## `gui/src/widgets/StatusBadge.h` — status pill API (28 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef STATUSBADGE_H` … | Include guard. |
| 3–6 | `#include <QColor>` … `#include <QWidget>` | Base widget plus the value types stored in the members. |
| 7–9 | `// Small rounded pill ...` … `class StatusBadge : public QWidget {` | Paints itself, so it subclasses `QWidget` instead of using a styled `QLabel`. |
| 10–18 | `public:` … `QSize minimumSizeHint() const override;` | Two setters (by alert status or arbitrary text/colour), a getter, and overridden size hints so layouts reserve exactly the painted size. |
| 19–21 | blank … `void paintEvent(QPaintEvent *event) override;` | The only protected member: custom painting. |
| 22–26 | blank … `QColor color_ = QColor("#f87171");` | State with sensible defaults (text "Open", red), so a default-constructed badge is valid.
| 27–28 | blank … `#endif` | Ends the guard.

### Notes for `StatusBadge.h`

- Painted widgets need `sizeHint` overrides; otherwise layouts would collapse them.
- The class stores only what it paints: a string and a colour.

## `gui/src/widgets/StatusBadge.cpp` — pill painting (63 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–6 | `#include "StatusBadge.h"` … `#include <QPainterPath>` | Own header, the UI helpers and the painter classes. |
| 7–11 | blank … `}` | Constructor: fixed size policy (the badge sizes to its text) and `WA_TransparentForMouseEvents` so clicks pass through to the table or button below.
| 12–18 | blank … `}` | `setStatus`: text and colour from the core status via `Ui` helpers, then `updateGeometry` (size may change) and `update` (repaint).
| 19–25 | blank … `}` | `setText`: same for arbitrary text/colour (used for severities).
| 26–31 | blank … `}` | `sizeHint`: measures the text with the same DemiBold 9 pt font used when painting and adds padding; height is fixed at 24.
| 32–35 | blank … `}` | `minimumSizeHint` equals `sizeHint`, so the badge never shrinks below readable size.
| 36–50 | blank … `drawRoundedRect(...)` | Paint setup: antialiasing, a one-pixel inset rect, a translucent fill (alpha 34) and a stronger border (alpha 140) derived from the accent colour, then a fully rounded capsule.
| 51–63 | blank … `}` | The status dot at x = 11 px, then the text in a lightened accent colour, vertically centred and starting after the dot.

### Notes for `StatusBadge.cpp`

- Alpha-modulated colours keep the badge legible on the dark panels without a second palette.
- Mouse transparency means a badge inside a clickable row never steals the click.
- `sizeHint` and `paintEvent` share the same font, which is what keeps text from clipping.

## `gui/src/widgets/KpiCard.h` — metric card API (27 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef KPICARD_H` … | Include guard. |
| 3–8 | `#include <QColor>` … `class QLabel;` | `QFrame` base, value types and a forward declaration of the labels it owns.
| 9–11 | `// Dashboard / analytics metric card.` … `class KpiCard : public QFrame {` | A `QFrame` so the QSS `#kpiCard` background/border applies.
| 12–18 | `public:` … `void setAccent(const QColor &accent);` | Constructor (title, value, subtitle, accent) and mutators used by `refresh()` on every page update.
| 19–24 | blank … `};` | Child labels for value/subtitle/dot and the stored accent colour.
| 25–27 | blank … `#endif` | Ends the guard.

### Notes for `KpiCard.h`

- Labels are raw child pointers owned by the layout; no deletion is needed.
- The constructor's default text makes the card useful before the first refresh.

## `gui/src/widgets/KpiCard.cpp` — metric card layout (51 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–6 | `#include "KpiCard.h"` … `#include <QVBoxLayout>` | Own header, UI helpers and layout classes. |
| 7–13 | blank … `setSizePolicy(...)` | Constructor: object name for QSS, 104 px minimum height and expanding width/fixed height so a row of cards stays even.
| 14–18 | blank … `root->setSpacing(4);` | Vertical root layout with compact margins and spacing.
| 19–28 | blank … `root->addLayout(top);` | Header row: the uppercased title in a `kpiTitle` label, a stretch, and a coloured "●" dot whose stylesheet uses the accent.
| 29–32 | blank … `root->addWidget(value_);` | The big value label (`kpiValue`).
| 33–38 | blank … `}` | The subtitle (`kpiSub`, word-wrapped so long explanations wrap instead of clipping).
| 39–42 | blank … `}` | `setValue`: updates the big number.
| 43–46 | blank … `}` | `setSubtitle`: updates the explanation line.
| 47–51 | blank … `}` | `setAccent`: stores the colour and restyles the dot.

### Notes for `KpiCard.cpp`

- Only the dot is styled inline; everything else comes from the global QSS by object name.
- Word-wrapped subtitles let the card show counts plus context ("34 alerts total · 201 suppressed") without truncation.

## `gui/src/widgets/IncidentCard.h` — alert summary card API (33 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef INCIDENTCARD_H` … | Include guard. |
| 3–5 | `#include <QFrame>` … `#include <QString>` | Base class and string.
| 6–8 | blank … `class StatusBadge;` | Forward declarations for the child widgets.
| 9–11 | `// Compact card ...` … `class IncidentCard : public QFrame {` | Summary of one alert for the Alerts/Investigation pages.
| 12–17 | `public:` … `int alertIndex() const { return alertIndex_; }` | Show an alert by index (`-1` clears), clear with a message, and query which alert is shown.
| 18–31 | blank … `};` | The remembered alert index, labels for every field and two badges.
| 32–33 | blank … `#endif` | Ends the guard.

### Notes for `IncidentCard.h`

- The card is stateless apart from `alertIndex_`; all text is re-derived from `alerts[]` in `setAlert`.
- Two `StatusBadge`s cover severity and workflow status.

## `gui/src/widgets/IncidentCard.cpp` — alert summary card (117 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–8 | `#include "IncidentCard.h"` … `#include <QVBoxLayout>` | Own header, badge widget, UI helpers and layouts. |
| 9–14 | blank … `}` | `fieldLabel`: an uppercased caption label with a small muted style.
| 15–21 | blank … `}` | `fieldValue`: a value label that is selectable by mouse (so IPs can be copied) with its own style.
| 22–29 | blank … `root->setSpacing(9);` | Constructor: object name, minimum width, and the vertical root layout.
| 30–41 | blank … `root->addLayout(head);` | Header row: the "Alert" headline, a stretch, then the severity and status badges (added in that order, right to left visually).
| 42–45 | blank … `root->addWidget(rule_);` | The rule name line.
| 46–51 | blank … `root->addWidget(placeholder_);` | Word-wrapped placeholder shown while nothing is selected.
| 52–59 | blank … `resolution_ = fieldValue("—");` | Grid layout with spacing, and a value label per field, initialised to an em dash.
| 60–71 | blank … `root->addLayout(grid);` | Places captions and values in a two-column grid (source IP/event, event time/analyst, simulated clock spanning both columns).
| 72–74 | blank … `}` | Clears the card once so it starts in the empty state.
| 75–89 | blank … `}` | `clear`: resets the index, headline, rule text, placeholder message, hides both badges and blanks every value. The default argument keeps call sites short.
| 90–117 | blank … `}` | `setAlert`: bounds-check (clear on invalid), remember the index, hide the placeholder, fill headline/rule, show severity and status badges, fill source IP, event id, formatted time, analyst, and either the raised/closed clock line or the still-open line.

### Notes for `IncidentCard.cpp`

- Every value is derived from the core `Alert` struct, so the card can never disagree with the alert table.
- `setVisible(false)` on the badges (rather than empty text) keeps the header balanced in the empty state.
- Selectable value labels are a small usability detail that matters when an analyst wants to copy an IP.

## `gui/src/widgets/BarChart.h` — bar chart API (37 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef BARCHART_H` … | Include guard. |
| 3–7 | `#include <QColor>` … `#include <QWidget>` | Value types used by the members plus the widget base. |
| 8–12 | `// Lightweight custom-painted ...` … `enum Orientation { Vertical, Horizontal };` | A painted chart (no Qt Charts dependency) with two layouts: vertical columns for time series, horizontal rows for rankings. |
| 13–14 | blank … `explicit BarChart(QWidget *parent = nullptr);` | Constructor. |
| 15–19 | blank … `void setAccent(const QColor &color);` | Public setters: title, full data set (labels, values, colour, orientation) and accent colour alone.
| 20–22 | blank … `QSize minimumSizeHint() const override;` | Size hints so layouts give the chart a sensible minimum.
| 23–26 | blank … `void paintEvent(QPaintEvent *event) override;` | The only painting entry point.
| 27–35 | blank … `void paintHorizontal(QPainter &p, const QRectF &area);` | State (title, labels, values, colour, orientation) and the two private painters split by orientation.
| 36–37 | blank … `#endif` | Ends the guard.

### Notes for `BarChart.h`

- Splitting vertical/horizontal painting keeps `paintEvent` short and each layout readable.
- `QPainter` is forward-declared implicitly through the reference parameters; the .cpp includes it.

## `gui/src/widgets/BarChart.cpp` — chart painting (172 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–6 | `#include "BarChart.h"` … `#include <QPainter>` | Own header, UI helpers, font metrics, gradients and the painter.
| 7–11 | blank … `}` | Constructor: expanding in both directions with a 180 px minimum height.
| 12–16 | blank … `}` | `setTitle` stores and repaints.
| 17–21 | blank … `}` | `setAccent` stores and repaints.
| 22–30 | blank … `}` | `setData` copies all four inputs and repaints; the default orientation keeps simple call sites short.
| 31–34 | blank … `}` | `sizeHint`: wide chart, taller when horizontal.
| 35–38 | blank … `}` | `minimumSizeHint`: the smallest size at which labels still fit.
| 39–44 | blank … `p.setRenderHint(QPainter::Antialiasing, true);` | `paintEvent`: painter with antialiasing.
| 45–50 | blank … `}` | Draws the title only when present, reserving 26 px for it and using the theme's text colour.
| 51–53 | blank … `if (area.height() < 20 ...) return;` | The drawing area excludes the title; too small an area aborts instead of painting garbage.
| 54–60 | blank … `}` | Empty-data state: a centred "No data yet" in muted colour.
| 61–64 | blank … `}` | Dispatch to the vertical or horizontal painter.
| 65–70 | blank … `}` | Vertical painter: clamp the count to the shorter of labels/values, compute the maximum (at least 1 to avoid division by zero).
| 71–75 | blank … `if (plot.height() < 12) return;` | Reserve 20 px for x labels; abort if the plot is too short.
| 76–83 | blank … `p.drawLine(plot.bottomLeft(), plot.bottomRight());` | Three dotted horizontal guide lines at quarter heights plus a solid baseline, in a translucent blue-grey.
| 84–90 | blank … `p.setFont(valueFont);` | Compute slot width per bar, bar width (62% of a slot, clamped 3–22 px), and the mono fonts for value and label text.
| 91–119 | `for (int i = 0; i < n; i++) {` … `}` | Per bar: proportional height from the max, a rounded rect filled with a top-light/bottom-dark gradient of the accent colour; the value is drawn above the bar when there is room (slot ≥ 16 px); x labels are drawn for all bars when there are ≤ 12, otherwise every third (for the 24-hour chart).
| 120–126 | blank … `}` | Horizontal painter: same clamping and max computation.
| 127–133 | blank … `labelWidth = qBound(...);` | Measure every label and reserve a label column between 60 px and 36% of the width (capped at 150), leaving 42 px for values.
| 134–136 | blank … `QRectF plot(...);` | Row height from the number of rows, bar height 52% of a row clamped 6–16 px, and the plot rectangle beside the labels.
| 137–149 | blank … `}` | Per row: the label (bright for the first three, muted afterwards) elided to the label column, drawn vertically centred.
| 150–155 | blank … `}` | Background track: a full-width rounded rect in translucent dark blue.
| 156–165 | blank … `}` | Value bar: proportional width (minimum 3 px for non-zero), a gradient that darkens with rank, rounded to a pill.
| 166–172 | blank … `}` | The numeric value right of the bar, then the function ends.

### Notes for `BarChart.cpp`

- Everything is painted; there are no child widgets, so 24-bar charts stay cheap.
- `qMax(1, max)` avoids division by zero for all-zero data sets.
- The horizontal layout doubles as a ranking chart: the top three labels are emphasised.

## `gui/src/widgets/TopologyMap.h` — interactive graph map API (58 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef TOPOLOGY_MAP_H` … | Include guard. |
| 3–10 | `#include <QPair>` … `#include <functional>` | Value types plus `std::function` for the click callback (no signals/slots without Q_OBJECT).
| 11–15 | `// Interactive painted graph ...` … `class TopologyMap : public QWidget {` | Paints the whole graph itself: device cards as nodes, weighted links as edges, with failure/cut/selection/highlight visual states.
| 16–17 | blank … `explicit TopologyMap(QWidget *parent = nullptr);` | Constructor. |
| 18–26 | blank … `std::function<void(int)> onDeviceClicked;` | Public API: highlight sets (node indices, undirected edge pairs, caption), clear, selection get/set, latency toggle, and the public click callback the page assigns.
| 27–29 | blank … `QSize minimumSizeHint() const override;` | Size hints.
| 30–35 | blank … `void leaveEvent(QEvent *event) override;` | Painting plus mouse press/move/leave for selection and hover.
| 36–48 | blank … `int activeLinkCount(int deviceIndex) const;` | Private `Geometry` (node centres + card size) and helpers: compute layout, hit-test a point, test highlight membership, count a device's links.
| 49–55 | blank … `bool showLatency_ = true;` | Stored highlight state, caption, selected and hovered indices, and the latency flag.
| 56–58 | blank … `#endif` | Ends the guard.

### Notes for `TopologyMap.h`

- The click callback is a public `std::function`, the Q_OBJECT-free equivalent of a signal.
- Highlight state is stored as plain vectors, so the page can rebuild it after any operation.

## `gui/src/widgets/TopologyMap.cpp` — painting and interaction (325 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–11 | `#include "TopologyMap.h"` … `#include <QToolTip>` | Own header, graph layout, UI helpers, core header (devices) and painter/mouse classes.
| 12–18 | blank … `}` | Constructor: mouse tracking for hover, 380 px minimum height, expanding policy and an arrow cursor.
| 19–26 | blank … `}` | `setHighlight` replaces the node/edge sets and caption, then repaints.
| 27–33 | blank … `}` | `clearHighlight` empties all three and repaints.
| 34–39 | blank … `}` | `setSelectedDevice` updates only on change to avoid needless repaints.
| 40–44 | blank … `}` | `setShowLatency` stores and repaints.
| 45–48 | blank … `}` | `sizeHint`: 860×520.
| 49–52 | blank … `}` | `minimumSizeHint`: 520×360, the smallest size where cards do not collide.
| 53–70 | blank … `}` | `computeGeometry`: card width scales with canvas width (74–98 px), a margin of half a card plus 18 px, 46 px top and 26 px bottom reserved; each device's normalised layout position is mapped into that rectangle and stored as its centre.
| 71–80 | blank … `}` | `hitTest`: iterates devices **backwards** (topmost painted last is tested first) and returns the first index whose card rectangle contains the point, else `-1`.
| 81–84 | blank … `}` | `isHighlightNode`: membership test.
| 85–92 | blank … `}` | `isHighlightEdge`: undirected match, accepting either endpoint order.
| 93–98 | blank … `}` | `activeLinkCount`: degree by walking the adjacency list.
| 99–105 | blank … `const QRectF canvas = ...;` | `paintEvent` setup: painter, antialiasing, a half-pixel inset canvas rect for crisp borders.
| 106–114 | blank … `p.drawRoundedRect(canvas, 14, 14);` | Backdrop: a diagonal three-stop dark gradient inside a rounded rect with a subtle border.
| 115–121 | blank … `}` | Decorative dot grid every 26 px, drawn as tiny ellipses.
| 122–134 | blank … `}` | Caption pill: default text or the uppercased caption, size from font metrics, coloured differently when a highlight is active, centred text.
| 135–140 | blank … `}` | When a caption is active, a small cyan pulse dot is drawn at the pill's left.
| 141–147 | blank … `}` | Empty-network message and early return.
| 148–149 | blank … | Compute the geometry once per paint.
| 150–160 | blank … `bool nearSelection = ...;` | Link pass setup (only `i < to` so each edge is drawn once): highlight, cut, offline-endpoint and near-selection flags, endpoints and midpoint.
| 161–181 | blank … `p.drawLine(a, b);` | Pen selection: a wide translucent glow plus a bright solid line for highlighted edges; red dashed for cut links; grey dotted when an endpoint is offline; brighter/thicker when adjacent to the selection or hover; then draw.
| 182–199 | blank … `}` | Latency tag at the midpoint for highlighted, cut or near-selection edges when enabled: text (`CUT · n ms` or `n ms`), measured pill background coloured by state, and centred text.
| 200–203 | blank … `for (int i = 0; i < deviceCount; i++) {` | Close the link loop and start the node pass.
| 204–214 | blank … `g.cardW, g.cardH);` | Per node: skip missing geometry, read type colour and the online/highlight/selected/hovered flags, compute the card rectangle.
| 215–221 | blank … `}` | Glow outline behind selected (cyan, thicker) or highlighted nodes.
| 222–233 | blank … `p.drawRoundedRect(r, 10, 10);` | Fill and border colours: translucent type colour when online, dark grey when offline; border overridden by selection, highlight or hover; dashed when offline; then draw the card.
| 234–239 | blank … `}` | Left type marker: a 4 px rounded vertical bar in the type colour (grey when offline).
| 240–248 | blank … `}` | Device name in DemiBold, elided to the card width, dimmed when offline.
| 249–253 | blank … `}` | Status dot: green online, red offline.
| 254–263 | blank … `}` | Second line: the IP in mono, or `OFFLINE`, elided.
| 264–270 | blank … `}` | Link-count chip in the lower-right corner.
| 271–292 | blank … `}` | Hover info strip at the bottom: a pill with id, type, IP, online state and link count, elided to fit the window.
| 293–305 | blank … `}` | `mousePressEvent`: on left click hit-test the position, select the node, repaint and invoke `onDeviceClicked` if set.
| 306–316 | blank … `}` | `mouseMoveEvent`: update hover, switch to a pointing-hand cursor over a node, repaint on change.
| 317–325 | blank … `}` | `leaveEvent`: clear hover and restore the arrow cursor.

### Notes for `TopologyMap.cpp`

- Layout is normalised and scaled at paint time, so resizing just works.
- Links are drawn before nodes so cards sit on top; `hitTest` iterates backwards to match that z-order.
- Every visual state (offline, cut, selected, hovered, highlighted) is a separate visual channel (colour, dash, glow, thickness), which keeps the map readable.

## `gui/src/widgets/TraceCanvas.h` — replay canvas API (35 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef TRACECANVAS_H` … | Include guard. |
| 3–8 | `#include <QWidget>` … `#include "TraceCollector.h"` | Widget base and the `TraceSession` model it replays.
| 9–11 | `// Painted replay surface ...` … `class TraceCanvas : public QWidget {` | Shows the active step, its label/index/value and a flowing grid of steps for one recorded operation.
| 12–13 | blank … `explicit TraceCanvas(QWidget *parent = nullptr);` | Constructor. |
| 14–24 | blank … `QSize minimumSizeHint() const override;` | Session control (set/clear), step navigation with clamping, step count, has-session, play flag, and size hints.
| 25–29 | blank … `private:` | Paint override and the private data marker.
| 30–33 | `TraceSession session_;` … `int step_ = 0;` | The copied session, whether one is loaded, whether replay is playing and the current step index.
| 34–35 | blank … `#endif` | Ends the guard.

### Notes for `TraceCanvas.h`

- The canvas owns a **copy** of the session, so later collector activity cannot mutate what is being replayed.
- All state is private with small accessors, keeping the paint code in control of clamping.

## `gui/src/widgets/TraceCanvas.cpp` — replay painting (271 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–7 | `#include "TraceCanvas.h"` … `#include <QPainterPath>` | Own header, UI helpers and painter classes.
| 8–23 | blank … `}` | `actionColor`: maps trace action words to semantic colours (compare amber, swap/rotate rose, relax purple, select/pop/remove/delete red, found/match/newKey green, notFound/empty/prune/suppressed orange, insert/push/enqueue/new cyan, visit/discover teal, dequeue/place/write green, default blue). This single function gives every step type a consistent colour.
| 24–28 | blank … `}` | Constructor: 300 px minimum height, expanding policy.
| 29–36 | blank … `}` | `setSession` copies the session, marks it loaded, resets step and playing, repaints.
| 37–44 | blank … `}` | `clearSession` resets everything to an empty state.
| 45–56 | blank … `}` | `setStep` ignores calls without a session, clamps to `[0, n-1]`, and repaints only when the value changes.
| 57–61 | blank … `}` | `setPlaying` stores the flag (the badge reflects it) and repaints.
| 62–65 | blank … `}` | `sizeHint`: 820×420.
| 66–69 | blank … `}` | `minimumSizeHint`: 360×290.
| 70–82 | blank … `p.drawRoundedRect(canvas, 14, 14);` | Paint setup: antialiasing, inset canvas, dark diagonal gradient, rounded background.
| 83–107 | blank … `}` | Empty state: a headline, an explanatory wrapped paragraph, and a decorative five-node chain with links (the middle node accented); then return.
| 108–114 | blank … `const QColor curColor = ...;` | Clamp the step defensively, fetch the current record and its action colour.
| 115–118 | blank … `p.drawText(... session_.title());` | Header: the session title in bold mono at the top-left.
| 119–131 | blank … `p.drawText(badgeRect, Qt::AlignCenter, badge);` | Replay badge at the top-right: "● REPLAYING" in green while playing, "TRACE REPLAY" in blue otherwise; width from font metrics.
| 132–137 | blank … `QString("step %1 / %2")...` | Step counter right-aligned under the title.
| 138–145 | blank … `}` | Progress track: a 4 px rounded dark bar and a cyan fill proportional to `step / (n - 1)` (minimum 5 px).
| 146–155 | blank … `}` | Hero box for the active step: rounded panel with an action-coloured border and a 4 px left accent bar.
| 156–161 | blank … `}` | The action word in bold mono, uppercased, in the action colour.
| 162–169 | blank … `}` | The step label in 11 pt mono, word-wrapped, with a "(no label)" fallback.
| 170–183 | blank … `};` | Local `drawChip` lambda: a rounded chip with a tiny caption and a big mono value.
| 184–188 | blank … `drawChip(chipVal, "VALUE / DEPTH", ...);` | Two chips at the hero's right: index/position and value/depth.
| 189–192 | blank … `if (area.height() < 48) return;` | The wrapped card area below the hero; nothing more is painted if it is too short.
| 193–203 | blank … `int pages = ...;` | Grid math: gap, card height (clamped 44–58), fixed card width, columns/rows that fit, cards per page, current page, visible range and total pages.
| 204–223 | blank … `p.drawRoundedRect(card, 8, 8);` | Per visible card: position in the grid, the record and its colour, flags for current/passed, fill and border colours that distinguish current (accent tint), passed (darker) and future (dimmest), and the rounded card itself.
| 224–229 | blank … `}` | Step number `#n` at the card's top-right.
| 230–235 | blank … `}` | Action name at the top-left, coloured by state.
| 236–245 | blank … `}` | Elided label line.
| 246–250 | blank … `}` | `idx · val` line at the bottom.
| 251–261 | blank … `}` | On the current card only, a small triangular play-head in the corner.
| 262–271 | blank … `}` | Page indicator at the bottom-right when there is more than one page.

### Notes for `TraceCanvas.cpp`

- The canvas is a pure function of (`session_`, `step_`, `playing_`): replay logic lives in the page, painting here.
- Cards beyond the visible page are simply not painted, which keeps long sessions (up to 450 steps) fast.
- Colour semantics are centralised in `actionColor`, so every structure's replay uses the same visual language.
