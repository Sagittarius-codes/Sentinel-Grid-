> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

# Chapter 05 — GUI Build System and Application Shell

This chapter covers the Qt project definition, the resource bundle, the `main()` bootstrap, and
`MainWindow`, the shell that owns the sidebar, the top bar, the nine stacked pages and the toast
overlay. Line numbers are 1-based and match the committed files.

## `gui/CMakeLists.txt` — Qt 6 target for the GUI (61 lines)

The build file configures one executable, `SentinelGrid`, that compiles both the GUI sources and
the Phase 1 core. `CMAKE_AUTOMOC` is deliberately off: there are no `Q_OBJECT` classes in the
project, so no meta-object compiler pass is needed, and every connection uses lambdas or
`std::function` callbacks. `CMAKE_AUTORCC` is on so `resources.qrc` is compiled into the binary
automatically.

| Lines | Code | Explanation |
|---|---|---|
| 1–9 | `cmake_minimum_required(VERSION 3.21)` … `set(CMAKE_AUTORCC ON)` | Project name/version, C++17 standard (required, no extensions so the code stays portable), and the three auto-tool flags: MOC and UIC off, RCC on. |
| 10–11 | blank … `find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)` | Locates Qt 6 and fails the configure step with a clear error if Core, Gui or Widgets is missing. |
| 12–13 | blank … `set(CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")` | Points at the repository root, where the Phase 1 core lives, so the GUI never duplicates core sources. |
| 14–35 | `set(GUI_SOURCES` … `)` | The complete GUI source list: entry point, shell, shared UI infrastructure, trace collector, widgets and all nine pages. Listing them explicitly (no globbing) means a new file must be registered deliberately.
| 36–43 | blank … `)` | `add_executable` combines the GUI sources, the three core translation units and the resource file into one target. The core is compiled into the GUI binary exactly as the console build compiles it.
| 44–49 | blank … `)` | Include directories: the GUI source roots (so pages can include widgets) and the core directory (for `monitor.h`/`trace.h`).
| 50–51 | blank … `target_link_libraries(...)` | Links the three Qt modules. Everything else is the C++ standard library.
| 52–56 | blank … `endif()` | On Windows the target becomes a `WIN32_EXECUTABLE`, i.e. a GUI subsystem binary without a console window.
| 57–61 | blank … `)` | Forces the executable into `gui/bin`, giving a predictable path for running and for the smoke-test commands.

### Notes for `gui/CMakeLists.txt`

- The same core files are compiled by both the console `g++` line and this CMake target; there is no second copy of the data structures.
- AUTOMOC off is a project convention, not an accident: no class declares `Q_OBJECT`.
- AUTORCC on embeds the fonts into the executable, so the GUI has no external asset dependency at runtime.

## `gui/resources.qrc` — bundled fonts (14 lines)

The Qt resource manifest embeds the Inter and JetBrains Mono font files into the binary under the `:/fonts/` prefix. Loading them at startup (`Ui::loadBundledFonts`) makes the typography identical on every machine regardless of installed fonts; the OFL licence texts are bundled too so the distribution stays licence-compliant.

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `<RCC>` … `<qresource prefix="/">` | Resource root. The prefix `/` plus the aliases below yields paths such as `:/fonts/Inter-Regular.ttf`. |
| 3–10 | `<file alias="fonts/Inter-Regular.ttf">fonts/Inter-Regular.ttf</file>` … | The eight font faces actually loaded: five Inter weights (Regular, Medium, SemiBold, Bold, ExtraBold) and three JetBrains Mono weights (Regular, Medium, Bold). |
| 11–12 | `<file alias="fonts/Inter-OFL.txt">…` | The two SIL Open Font License texts, shipped with the fonts as the licence requires. |
| 13–14 | `</qresource>` … `</RCC>` | Closes the resource bundle.

## `gui/src/main.cpp` — application bootstrap (53 lines)

The entry point creates the Qt application, loads fonts and the global stylesheet, parses the optional `--smoke` argument, installs the trace collector and shows the main window after preloading the demo pipeline.

| Lines | Code | Explanation |
|---|---|---|
| 1–5 | `#include <QApplication>` … `#include <QTimer>` | Qt headers needed for the app object, directory/argument handling, font selection and the delayed smoke run. |
| 6–9 | blank … `#include "UiCommon.h"` | Project headers: the shell, the trace collector and the shared UI helpers. |
| 10–15 | `// Sentinel Grid ...` … `//                                and smoke_log.txt into dir (default: ./smoke_shots)` | Usage comment documenting launch vs. smoke mode. |
| 16–21 | `int main(int argc, char *argv[]) {` … `app.setStyle("Fusion");` | Creates the application, sets human-readable metadata (used by window titles and settings paths) and picks the Fusion style, which respects the custom stylesheet consistently on Windows.
| 22–25 | blank … `app.setStyleSheet(Ui::appStyleSheet());` | Loads the bundled fonts (falling back silently if they are missing) and applies the global dark theme stylesheet once for the whole application.
| 26–27 | blank … `QString smokeDir;` | Smoke-mode flag and output directory. |
| 28–37 | `const QStringList args = ...` … `}` | Scans arguments for `--smoke`, optionally followed by a directory (anything not starting with `--`). Defaults to `./smoke_shots`. |
| 38–40 | blank … `TraceCollector::instance().setRecording(true);` | Turns recording on **before** the window is built so the startup pipeline's traces are already captured for the Displays page.
| 41–44 | blank … `window.show();` | Constructs the shell (which initialises defaults and builds all pages), preloads the demo state and shows the window.
| 45–51 | blank … `}` | In smoke mode schedules the scripted run 700 ms after the event loop starts (giving Qt time to lay out and paint), then exits with code 0.
| 52–53 | `return app.exec();` … `}` | Normal mode enters the Qt event loop; the return value is the process exit code.

### Notes for `gui/src/main.cpp`

- `--smoke` is what makes the GUI testable without a display; the same binary runs interactively.
- Font loading is best-effort: a missing resource simply falls back to system fonts.
- The trace collector is enabled before any window exists, so no early traces are lost.

## `gui/src/MainWindow.h` — the shell's interface (96 lines)

Declares the main window: public navigation/refresh/toast/smoke API, one private slot set per responsibility, and pointers to every page. Forward declarations keep the header light; only `UiCommon.h` (for `AppContext`) is included.

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef MAINWINDOW_H` … | Include guard. |
| 3–9 | `#include <QMainWindow>` … `#include "UiCommon.h"` | The base class, the Qt value types stored as members, and the shared context definition. |
| 10–16 | `class QFrame;` … `class QTimer;` | Forward declarations of Qt classes used only through pointers, avoiding Qt includes in the header.
| 17–26 | `class DashboardPage;` … `class SystemPage;` | Forward declarations of the nine page classes; `MainWindow.cpp` includes their real headers.
| 27–31 | `// Main application shell...` … `class MainWindow : public QMainWindow {` | Class comment and declaration. No `Q_OBJECT` macro by design.
| 32–46 | `public:` … `QStringList runSmoke(const QString &outDir);` | Public API: constructor, startup preload, navigation, global refresh, toast display, current page accessor, and the offscreen smoke runner.
| 47–50 | blank … `void resizeEvent(QResizeEvent *event) override;` | Repositions the toast and re-elides the subtitle when the window resizes.
| 51–65 | `private:` … `static QPushButton *findButton(...)` | Private helpers: wiring, UI construction, per-page refresh, chrome/subtitle/toast updates, the five pipeline actions, the demo, and a recursive button finder used by the smoke test.
| 66–67 | blank … `Ui::AppContext ctx_;` | The callback bundle shared with every page.
| 68–72 | blank … `QVector<QPair<QString, QString>> titles_;` | Sidebar, stack, navigation buttons and each page's (title, subtitle) pair.
| 73–77 | blank … `QLabel *clockLabel_;` | Top-bar title/subtitle labels, the full subtitle text (for eliding) and the simulation clock label.
| 78–81 | blank … `QTimer *toastTimer_;` | The toast overlay and its single-shot hide timer.
| 82–93 | blank … `int currentPage_ = 0;` | Strongly typed pointers to all nine pages and the currently visible index.
| 94–96 | `};` … `#endif // MAINWINDOW_H` | Ends the class and the guard.

### Notes for `gui/src/MainWindow.h`

- Pages are owned by the `QStackedWidget` (Qt parent/child ownership), so the raw pointers are non-owning views.
- `runSmoke` is public so `main.cpp` can trigger it; everything else is private.
- The header includes only what it needs; page headers stay in the .cpp, which keeps rebuilds local.

## `gui/src/MainWindow.cpp` — shell implementation (583 lines)

The constructor builds the page-title table, initialises the core defaults (pages read rule names and severities while constructing their widgets), wires the shared context and builds the UI. The rest of the file is layout, navigation, global pipeline actions, the full demo, and the scripted smoke test.

| Lines | Code | Explanation |
|---|---|---|
| 1–11 | `#include "MainWindow.h"` … `#include "pages/TopologyPage.h"` | Own header, trace collector and all page headers.
| 12–28 | blank … `#include <QWidget>` | Qt headers for every widget used below (layouts, labels, buttons, spin boxes, stacked widget, file/stream helpers, timer).
| 29–33 | blank … `setWindowTitle(...)` | Constructor: default size 1500×930, minimum 1220×780 (the layout's compact limit) and the window title.
| 34–52 | blank … `titles_ << ...;` | Builds the (title, subtitle) pair for each of the nine pages in navigation order. The subtitles name the module and the structures it demonstrates.
| 53–59 | `// Pages read the core arrays...` … `initDetection();` | Initialises the topology and detection defaults **before** constructing pages, because page constructors read `rules[]`, severities and device data to build their widgets.
| 60–64 | blank … `navigateTo(0);` | Wires callbacks, builds the whole widget tree, and shows the dashboard.
| 65–75 | `// ---------------- context ----------------` … `}` | Assigns every `Ui::AppContext` callback to a member function with small capturing lambdas. Pages therefore never know about `MainWindow`, only about the function objects.
| 76–88 | blank … `}` | `buildUi`: create the central widget with a zero-margin horizontal layout and split it into sidebar + content.
| 89–96 | blank … `lay->setSpacing(6);` | Sidebar frame: fixed 238 px width, object name `sidebar` (styled by QSS), padding and spacing.
| 97–117 | blank … `lay->addSpacing(16);` | Brand block: a rounded "SG" logo label with an inline stylesheet, and the "Sentinel Grid"/"IDS SIMULATOR · QT 6" vertical text stack.
| 118–122 | blank … `lay->addSpacing(2);` | Small "WORKSPACE" caption above the navigation.
| 123–136 | blank … `}` | Creates the nine checkable navigation buttons labelled `01 Dashboard` … `09 System`, each connected to `navigateTo(i)` through a capturing lambda; stores them for later check-state updates.
| 137–145 | blank … `lay->addSpacing(8);` | Stretch pushes the footer down; then the "Run full demo" ghost button connected to `doRunDemo`.
| 146–153 | blank … `rootLay->addWidget(sidebar_, 0);` | Footer note (simulated data, seed, tech stack) and insertion of the sidebar into the root layout with stretch 0.
| 154–159 | blank … `contentLay->setSpacing(0);` | `buildContent`: a vertical container for the top bar, the page host and the toast overlay.
| 160–184 | blank … `topLay->addWidget(clockLabel_);` | Top bar: title + subtitle labels (subtitle configured with an `Ignored` size policy so eliding can shrink it) and the monospaced simulation clock label.
| 185–198 | blank … `contentLay->addWidget(topbar, 0);` | The three global pipeline buttons (Generate 1,200 / Process queue / Run detection) with tooltips naming the exact core call, connected to the corresponding member actions.
| 199–227 | blank … `rootLay->addWidget(content, 1);` | Page host: creates all nine pages with the shared context, inserts them into the `QStackedWidget` in navigation order, and gives the stack all remaining vertical space.
| 228–244 | blank … `}` | Toast overlay: a `QFrame` child of the central widget (so it floats above pages) with a wrapped label, hidden by default, plus a single-shot `QTimer` that hides it after the timeout.
| 245–250 | blank … `}` | `resizeEvent`: always re-elides the subtitle and repositions a visible toast after the base class handles the resize.
| 251–264 | blank … `}` | `updateSubtitle`: if the label has real width, elide the full subtitle with `QFontMetrics::elidedText` and keep the full text as a tooltip; otherwise show it unelided (layout not done yet).
| 265–275 | blank … `}` | `positionToast`: centres the toast horizontally in the content area (right of the sidebar) but clamps it to the window with a 12 px margin, and pins it 24 px above the bottom.
| 276–306 | blank … `}` | `showToast`: picks border/text colours per kind (ok/warn/error/info), restyles the frame and label, measures the message (generous slack so single-line messages never wrap), clamps the width, computes the wrapped height, shows/raises the toast and restarts the 4.6 s timer.
| 307–322 | blank … `}` | `refreshPage`: dispatches to the matching page's `refresh()` by index (with null guards).
| 323–327 | blank … `}` | `refreshAll`: refreshes all nine pages then the shared chrome.
| 328–338 | blank … `}` | `updateChrome`: shows simulated minutes, open priority-queue alerts and trace sessions in the clock label, and annotates the Alerts nav entry with the open count.
| 339–353 | blank … `}` | `navigateTo`: validates the index, switches the stack, updates the checked nav button, sets/elides the title pair, refreshes that page and the chrome, and repositions a visible toast.

| 354–363 | blank … `}` | `preloadDemoState`: the startup pipeline — topology defaults, detection defaults, 1,200 events, queue processing, detection, then a full refresh. Mirrors the head of the console demo.
| 364–371 | blank … `}` | `doGenerateEvents`: regenerate 1,200 events, read the queue size, refresh everything and toast a summary.
| 372–387 | blank … `}` | `doProcessQueue`: guards the empty/no-events cases with meaning-specific toasts, then drains the queue and reports the resulting hash/AVL/trie statistics.
| 388–398 | blank … `}` | `doRunDetection`: guards the empty case, runs detection and reports created/suppressed/queue totals.
| 399–405 | blank … `}` | `doSaveState`: calls `saveAll`, refreshes (the System page's file table changes) and toasts the core message with success/error styling.
| 406–431 | blank … `}` | `doRunDemo`: the complete scripted session in the GUI — reset topology/detection, generate, process, detect, process the three most urgent alerts, resolve one, mark one false positive, write the incident report for `203.0.113.66` and the weekly report, save state, then toast a summary of every outcome.
| 432–440 | blank … `}` | `findButton`: breadth-first search over a widget tree for a `QPushButton` with an exact text, used by the smoke test to click the same buttons a user would.
| 441–452 | blank … `};` | `runSmoke`: ensures the output directory exists and defines `shot(name)`, which pumps pending events twice (so layout/paint work completes) and saves the window as a PNG, recording the path on success.
| 453–460 | blank … `}` | Saves one screenshot of every page in its default state, named `NN_slug.png`.
| 461–471 | blank … `shot("10_events_search_ip.png");` | Events page: locates the IP line edit by placeholder, types `203.0.113.66`, clicks the hash-search button and captures the result.
| 472–481 | blank … `shot("12_detection_rerun.png");` | Topology page: clicks "Run algorithm" (default BFS) and captures; Detection page: clicks the top bar's "Run detection" and captures.
| 482–488 | blank … `shot("13_alerts_after_resolve.png");` | Alerts page: processes the most urgent alert, then resolves it, and captures the workflow state.
| 489–493 | blank … `shot("14_investigation_report.png");` | Investigation page: generates the incident report for the default IP and captures.
| 494–499 | blank … | Analytics page: writes the weekly report and captures; trailing blank line.
| 500–506 | `// ---- 8) Displays...` … `shot("16_displays_replay.png");` | Displays page: steps the newest trace session three times with "Next" and captures the replay.
| 507–511 | blank … `shot("17_system_saved.png");` | System page: saves state and captures the refreshed persistence table.
| 512–515 | blank … `shot("18_dashboard_updated.png");` | Returns to the dashboard to show the post-workflow state.
| 516–547 | blank … `}` | Builds the smoke log: device/event/hash/AVL/trie statistics, a hash lookup, alert and status counts, trace session totals and the newest session, and which save/report files exist in the working directory.
| 548–572 | blank … | Rule-editing round trip: finds the three threshold spin boxes by tooltip, sets them to 1, clicks "Apply rule changes", verifies `rules[1]/[2]/[5]` really changed, reruns detection, captures `19_detection_edited_rules.png`, and logs the alert/suppressed deltas.
| 573–583 | blank … `}` | Appends the screenshot count, then writes `smoke_log.txt` (all log lines plus one `shot:` line per saved file) into the output directory and returns the saved paths.

### Notes for `gui/src/MainWindow.cpp`

- **Construction order matters:** `initTopology()`/`initDetection()` run before pages are created because page constructors read the core arrays.
- **Callback-based decoupling:** pages receive only `Ui::AppContext`, so no page includes `MainWindow.h`.
- **Sizing:** the 1220×780 minimum matches the tightest page layout; the smoke run uses the default window size.
- **Smoke test is real interaction:** it clicks actual buttons found by text, so a renamed button or broken connection fails the test instead of passing silently.
- **Toast geometry** is computed from font metrics and clamped to the window, which is why long save messages stay on one line.
- **The `.arg()` chains** in the pipeline actions format compact summaries of core counters for the toasts.

