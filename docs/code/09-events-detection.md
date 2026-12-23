# Chapter 09 — Pages: Events and Detection

This chapter covers the two pages that expose the event pipeline and the detection engine. Both
read the core arrays directly and mutate state only through the API in `monitor.h`. Line numbers
are 1-based and match the committed files.

## `gui/src/pages/EventsPage.h` — events page API (61 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef EVENTS_PAGE_H` … | Include guard. |
| 3–13 | `#include <QWidget>` … `class QTableWidget;` | Base, shared context and forward declarations of the widgets owned by the page.
| 14–20 | blank … `void refresh();` | Comment, class declaration, constructor and refresh entry point.
| 21–23 | blank … `enum Mode { AllEvents, ById, ByIp, Filtered };` | Private section and the view mode, which remembers what the table currently shows so `refresh()` can re-apply the same view after the underlying data changes.
| 24–33 | blank … `void updateSelectedDetail(int row);` | Private actions: fill the view, the four view builders, re-apply, AVL removal, index panel and row detail.
| 34–54 | blank … `QVector<int> currentView_;` | Widgets owned by the page (table, labels, stats, hash box, inputs, combos) plus the indices currently displayed, used to map a clicked row back to an event.
| 55–61 | blank … `#endif` | View state (`mode_`, last id, last IP) and the end of the class and guard.

### Notes for `EventsPage.h`

- The `Mode` enum plus `lastId_`/`lastIp_` make the page stateless from the user's point of view: a global refresh never loses the current search.
- `currentView_` is the bridge between table rows and event indices.

## `gui/src/pages/EventsPage.cpp` — event stream page (444 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–15 | `#include "EventsPage.h"` … `#include <QVBoxLayout>` | Own header and the Qt classes used.
| 16–21 | blank … `}` | `evKey`: muted caption label for the index-health grid.
| 22–28 | blank … `}` | `evValue`: bright, right-aligned value label.
| 29–33 | blank … `root->setSpacing(12);` | Constructor and root layout.
| 34–39 | blank … `barLay->setSpacing(9);` | Toolbar panel.
| 40–48 | `QPushButton *genBtn = ...` … `barLay->addWidget(queueLabel_);` | Generate (primary) and Process Queue (ghost) buttons with tooltips, a stretch, and the queue status label.
| 49–51 | blank … `}` | Adds the toolbar and connects both buttons to the corresponding `AppContext` callbacks.
| 52–60 | blank … `leftLay->setSpacing(8);` | Main split layout and the left panel.
| 61–74 | blank … `idSpin_->setMaximumWidth(100);` | Search row: IP line edit (placeholder with an example, max width) plus the hash-search button, and an id spin box (1..MAX_EVENTS, default 1083, "ID " prefix) plus the linear-search button.
| 75–84 | blank … `});` | Adds the row widgets and connects the IP button, Enter key and id button to `showIp`/`showId`.
| 85–96 | blank … `QPushButton *allBtn = ...;` | Filter row: type combo (Any + five types), severity combo (Any + four levels), day combo (Any + Day 1..7), apply and show-all buttons.
| 97–106 | blank … `});` | Adds the row widgets and connects apply/show-all.
| 107–111 | blank … `leftLay->addWidget(viewLabel_);` | The view label that describes the current table contents, initially empty-state text.
| 112–125 | blank … `table_->verticalHeader()->setDefaultSectionSize(26);` | The nine-column event table; the first seven columns size to content and both device columns stretch; compact 26 px rows.
| 126–134 | blank … `main->addWidget(leftPanel, 1);` | Adds the table and the detail label (word-wrapped, mono, framed), connects row clicks to `updateSelectedDetail`, and places the panel in the split.
| 135–146 | blank … `grid->setVerticalSpacing(6);` | Right index panel (318–350 px) and its "Index health" grid.
| 147–160 | blank … `addRow("Observed-IP trie", statTrie_);` | A lambda creates a caption + value pair per row; rows for events, queue, hash, longest chain, AVL, AVL root and trie.
| 161–168 | blank … `rightLay->addWidget(mixLabel_);` | Column stretch, the grid, and the event-mix label (rich text, framed).
| 169–180 | blank … `}` | Hash-chain section: title, read-only mono text box with a placeholder, and the "Remove event from AVL index…" button with a tooltip, connected to `removeFromAvl`.
| 181–184 | blank … `}` | Adds the right panel and the main split to the root.
| 185–189 | blank … `viewLabel_->setText(title);` | `setView`: remembers the displayed indices and updates the caption.
| 190–196 | blank … `for (int c = 0; c < 9; c++) hh->setSectionResizeMode(c, QHeaderView::Fixed);` | The performance fix: filling 1,200 rows while columns auto-size is quadratic because each change re-measures rows. The header is switched to fixed during the fill.
| 197–216 | blank … `table_->setUpdatesEnabled(true);` | Bulk fill with updates disabled: one row per index (skipping stale ones), each column filled with formatted and styled cells.
| 217–224 | blank … `}` | Restores the resize modes once (seven content-sized, two stretched), clears the selection and writes the detail hint.
| 225–239 | blank … `}` | `showAll`: resets the three filter combos, shows the empty state or every event index in chronological order with a caption naming the sort order.
| 240–260 | blank … `}` | `showId`: remembers the id, guards the empty case, searches linearly, shows either "no event with ID" or the single found event (also selecting its row and updating the detail), and toasts when announcing.
| 261–294 | blank … `}` | `showIp`: validates the input, remembers the IP, guards empty events and an empty hash, looks the IP up, collects its events chronologically through the core, fills the view and toasts the event/alert counts.
| 295–322 | blank … `}` | `showFiltered`: converts the combo indices to predicates (type `-1` = any, severity `0` = any, day `0` = any, day converted to a minute window), scans all events, builds a human-readable filter description and shows the result.
| 323–331 | blank … `}` | `applyMode`: dispatches to the matching view builder with announcements off.
| 332–344 | blank … `}` | `updateSelectedDetail`: maps the row to an event and writes a one-line summary (id, time, type, severity), endpoints and devices, service and array index into the detail label.
| 345–369 | blank … `}` | `removeFromAvl`: guards an empty tree, asks for an id, finds it linearly, and removes exactly that event from the AVL index (the event array is untouched), toasting whether it was found.
| 370–384 | blank … | `updateIndexPanel` start: recounts events by type and severity (bounds-checked) and writes the rich-text mix summary.
| 385–394 | blank … | Queue status line: none yet, pending count with a hint, or "all indexed".
| 395–409 | blank … | Index health values: events + distinct timestamps, queue, hash IPs/buckets, longest chain, AVL nodes/height, AVL root time and balance, trie keys/nodes.
| 410–432 | blank … `}` | Hash-chain dump: a summary line, then every non-empty bucket as `[bucket] ip (n) -> ...`, or an explanatory line when empty.
| 433–444 | blank … `}` | `refresh`: updates the index panel, resets the table and labels when there are no events, otherwise re-applies the current mode.

### Notes for `EventsPage.cpp`

- The page distinguishes hash search (IP) from linear search (id) and binary-search-based filtering (time window) exactly like the console.
- Filtering is a linear scan with three optional predicates; the day filter converts to a minute window.
- `applyMode()` is what makes refresh safe: it re-runs the last view builder with `announce = false`, so no toast is repeated.
- The index panel doubles as a live demonstration of the hash table's chains and of the AVL/trie statistics.
