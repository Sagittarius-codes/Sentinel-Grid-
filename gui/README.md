# Sentinel Grid GUI (Phase 2) — Qt 6 Widgets

The native desktop front end for Sentinel Grid. It links the Phase 1 C++ core
(`trace.cpp`, `structures.cpp`, `monitor.cpp`) unchanged and adds nine
interactive pages, a hand-painted topology map, and a Displays page that
replays every traced data-structure operation.

All data is simulated in memory. The GUI never opens a socket or touches a
real system.

## Requirements

- CMake ≥ 3.21 and a C++17 compiler (tested: MSYS2 MinGW-w64 g++ 16.2)
- Qt 6 with the Core, Gui and Widgets modules (tested: Qt 6.10 on MSYS2 UCRT64)
- Ninja (optional, any CMake generator works)

## Build (Windows / MSYS2 UCRT64)

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
cmake -S gui -B gui/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build gui/build
```

The executable is written to `gui/bin/SentinelGrid.exe`. Runtime Qt DLLs come
from `C:\msys64\ucrt64\bin` on `PATH` (or run from that environment).

Linux/macOS (with Qt 6 installed):

```bash
cmake -S gui -B gui/build -DCMAKE_BUILD_TYPE=Release
cmake --build gui/build
```

## Run

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
.\gui\bin\SentinelGrid.exe
```

On startup the app preloads the demo pipeline: default topology, default
detection state, 1,200 events, queue processing, a detection run and a full
page refresh. Generated `*.txt` files and reports are written to the working
directory exactly like the console build.

### Offscreen smoke test

`--smoke [outDir]` runs the whole UI without a visible window (use with
`QT_QPA_PLATFORM=offscreen`), cycles every page, clicks through a scripted
workflow (hash search, BFS, detection rerun, alert resolve, incident report,
weekly report, trace replay, save state, rule-threshold edit), saves one PNG
per step plus `smoke_log.txt` into `outDir` (default `./smoke_shots`) and exits
with code 0. This is how the UI is verified in CI-like environments.

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
.\gui\bin\SentinelGrid.exe --smoke test_outputs\gui_smoke
```

## Pages

| # | Page | What it does |
|---|---|---|
| 01 | Dashboard | KPI cards, hourly activity, severity mix, top alerts, operational state, quick pipeline actions |
| 02 | Topology | Adjacency-list graph map; add/remove devices and links; toggle failures; BFS/DFS/Dijkstra/Prim with highlighted traversal |
| 03 | Events | Generate/process the 1,200-event stream; hash-IP search; linear ID search; filters; index health; hash bucket chains |
| 04 | Detection | Editable six-rule table with thresholds/windows; suspicious-indicator trie editor; duplicate interval; results chart and per-rule counts |
| 05 | Alerts | Priority queue with status/severity filters; peek/process/undo; incident card; status workflow; escalation watch; history stack |
| 06 | Investigation | Per-IP hash activity and linked alerts; trie prefix search; adjacency neighbours; Dijkstra path; suspicious AVL timeline; rankings and incident report |
| 07 | Analytics | Charts for hourly/daily/rule activity; top alert IPs (max heap); device volumes (quick sort); daily and weekly reports |
| 08 | Displays | Replay any recorded trace session step by step (play/pause, slider, speed) with a step table |
| 09 | System | Save/load/reset state; persistence file table; action log; runtime diagnostics; verbose/record toggles; rebuild indexes |

## Source layout

```
gui/
  CMakeLists.txt        Qt 6 target; compiles the Phase 1 core from ..
  resources.qrc         Bundled Inter + JetBrains Mono fonts (OFL)
  fonts/                Font files and their OFL licenses
  src/
    main.cpp            QApplication bootstrap, fonts, stylesheet, --smoke
    MainWindow.*        Sidebar, top bar, stacked pages, toasts, demo actions
    UiCommon.*          AppContext callbacks, palette, labels, QSS, factories
    GraphLayout.*       Fixed node coordinates for the topology map
    TraceCollector.*    Trace sink -> recorded sessions for Displays
    widgets/            StatusBadge, KpiCard, IncidentCard, BarChart,
                        TopologyMap, TraceCanvas
    pages/              One file per page (Dashboard ... System)
```

## Notes

- `CMAKE_AUTOMOC` is off on purpose: every widget is a plain class and all
  connections use lambdas or `std::function` callbacks (`Ui::AppContext`),
  mirroring the "no classes/templates in the core" style in the GUI layer too.
- The GUI layer may use STL (it is not part of the restricted core), but the
  pages mostly work with Qt containers and the core's fixed arrays.
- Fonts: Inter and JetBrains Mono are bundled under the SIL Open Font License;
  see `fonts/*-OFL.txt`.
