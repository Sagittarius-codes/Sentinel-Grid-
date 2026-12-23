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
