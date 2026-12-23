# Sentinel Grid — The Complete Project Guide

This guide is the long-form companion to the source code. It explains what the project is, how
the repository is organised, how the two phases share one core, which data structure does which
real job, what happens during a full session, and how to build and run everything. Detailed,
line-by-line explanations of every source file live in [`docs/code/`](code/README.md).

> **Simulated data only.** Sentinel Grid never opens a socket or contacts a real host. All
> devices, IP addresses, events, alerts and analysts are fabricated in memory with a seeded
> pseudo-random generator (seed `20261223u`), so every run produces the same 1,200 events.

---

## 1. What the project is

Sentinel Grid is a Cybersecurity Network Monitoring and Intrusion Detection Simulator for the
Data Structures end-semester project (Project 4). It behaves like a miniature security
operations centre (SOC):

1. it maintains a small monitored network (devices and links) and can simulate failures;
2. it generates 1,200 security events over seven simulated days, including planted attacks;
3. it ingests events through a queue and indexes them by IP address and by timestamp;
4. it evaluates six transparent detection rules and raises prioritized alerts;
5. it walks analysts through an alert workflow with statuses, undo and a history stack;
6. it lets an analyst investigate an IP or a device and export reports;
7. it computes analytics (top talkers, busiest devices, hourly activity) and persists state.

The point of the project is that **every required data structure is hand-written and does a real
job** in that pipeline: no STL containers, no `<algorithm>`, no classes/templates/smart pointers
in the core.

## 2. Repository map

```
DSA/
├── monitor.h              shared contract: constants, structs, globals, prototypes
├── structures.cpp         hand-written data structures (graph, hash, AVL, queue, tries,
│                          heaps, sorts, searches, analyst ring, history stack)
├── monitor.cpp            domain logic: seeds, generator, rules, alerts, investigation,
│                          analytics, reports, persistence
├── main_console.cpp       Phase 1 console front end + scripted full demo
├── vite-app/              Phase 2 web GUI (Vite + React 19 + TS + Tailwind + shadcn/ui)
│   ├── README.md          web app build/run instructions
│   └── src/
│       ├── sim/core.ts    TypeScript port of the core (same seed, rules, structures)
│       ├── sim/store.ts   subscription store + pipeline actions
│       ├── pages/         Dashboard ... System (one file per page)
│       ├── components/    KpiCard, BarChart, Toast, ui/ (shadcn components)
│       └── hooks/         use-sim (re-render on simulation changes)
├── docs/
│   ├── REPORT.md          architecture report
│   ├── FLOWCHARTS.md      Mermaid and ASCII flowcharts
│   ├── TEST_CASES.md      test plan with actual captured results
│   ├── USER_MANUAL.md     step-by-step usage guide
│   ├── GUIDE.md           this overview
│   └── code/              line-by-line code guide (one chapter per file group)
├── README.md
└── .gitignore
```

## 3. Two phases, one core

**Phase 1 (console)** is a complete program on its own: `main_console.cpp` provides numbered
menus for every module, and the full demonstration script (`runFullDemo`) walks through the
entire pipeline. It builds with a single `g++` command.

**Phase 2 (GUI)** adds `gui/`, a Qt 6 Widgets application. It **does not fork the core**: the
CMake target compiles the same `trace.cpp`, `structures.cpp` and `monitor.cpp`. The GUI is just a
different front end that reads the same global arrays and calls the same functions. This is why
the console and the GUI always show identical numbers for the same seed.

The web GUI does not link the C++ core directly: `vite-app/src/sim/core.ts` is a faithful
TypeScript port of the same constants, seeded generator, hand-written structures, rules and
workflow. Both implementations therefore produce the same results for the same seed (1,200
events, 34 alerts, 201 suppressed duplicates). The C++ version remains the graded console
artifact and the reference implementation.

## 4. Core architecture

```
                 console front end                Qt 6 front end
                main_console.cpp                 gui/src (pages, widgets)
                        \                              /
                         \      both call the same   /
                          v          functions      v
                    +----------------------------------+
                    |            monitor.cpp           |  domain logic
                    | generator · rules · alerts ·     |
                    | workflow · investigation ·       |
                    | analytics · reports · files      |
                    +----------------+-----------------+
                                     | uses
                    +----------------v-----------------+
                    |          structures.cpp          |  hand-written structures
                    | graph · hash · AVL · queue ·     |
                    | tries · heaps · sorts · ring ·   |
                    | history stack                    |
                    +----------------+-----------------+
                                     | uses
                    +----------------v-----------------+
                    |      monitor.h  (contract)       |
                    +----------------------------------+
```

`monitor.h` is the single shared header: constants, enums, structs, `extern` globals and every
function prototype. There is no class hierarchy in the core; state lives in fixed-size global
arrays with counters, exactly like the earlier assignments.

## 5. Where each data structure does real work

| Structure | Implementation | Real job in Sentinel Grid |
|---|---|---|
| Adjacency-list graph | `Device::head` → linked `AdjNode` list | Topology, BFS/DFS reachability, Dijkstra shortest paths, Prim MST |
| Separate-chaining hash table | `HashEntry *hashTable[101]` | IP → linked event indices + linked alert counts; IP search |
| Time-indexed AVL tree | `TimeNode` with per-time `EventPtr` list | Distinct timestamps, range queries, suspicious timeline |
| Trie | `TrieNode *ipTrie`, `*suspiciousTrie` | Observed-IP prefix search; suspicious IP/prefix matching |
| Min-heap priority queue | alert index heap | Open alerts ordered by severity, then event time, then id |
| Max heap | `maxHeapBuildRank` / `maxHeapPopRank` | Rank IPs by alert count |
| Linked FIFO queue | `QueueNode` front/rear | Events waiting to be indexed |
| Circular queue | analyst ring | Round-robin analyst assignment |
| Linked stack | `HistoryNode *historyTop` | Undoable investigation history |
| Merge sort | `mergeSortEvents` | Events ordered by time, then id |
| Quick sort | `quickSortRanks` | Device event-volume ranking |
| Insertion sort | `insertionSortAlertIndices` | Alerts by severity |
| Linear search | `linearSearchEventById` | Event lookup by id |
| Binary search | `lowerBoundTime` / `upperBoundTime` | Event time-window bounds |
| File persistence | plain `ifstream`/`ofstream` | Save/load the six state files |

## 6. A guided walkthrough of one session

**Start.** The console calls `initDetection()` and `initTopology()`; the GUI does the same while
constructing its pages, then preloads the demo pipeline. The topology is a 16-device simulated
network (routers, switches, workstations, servers) with 18 links.

**Generate.** `generateEvents(1200)` resets events, the FIFO queue, the hash table, the AVL tree,
the observed-IP trie and the alert system, seeds the RNG with `20261223u`, emits 1,080 baseline
events plus 120 planted suspicious ones, sorts everything chronologically with merge sort and
enqueues all events into the linked FIFO queue.

**Process.** `processEventQueue()` dequeues each event and inserts it into the hash table (keyed
by both source and destination IP), the time-indexed AVL tree and the observed-IP trie. After
this, IP lookups are O(1) average, time-range queries are O(log n + k) and prefix queries walk the
trie.

**Detect.** `runDetection()` first processes any pending queue events, then evaluates the six
rules. Each rule may raise an alert; duplicate suppression counts an alert from the same rule and
source IP inside `duplicateInterval` minutes as suppressed instead of creating it. Alerts go into
the min-heap priority queue ordered by severity (descending), event time (ascending), then alert
id.

**Respond.** `processNextAlert()` pops the most urgent open alert, assigns an analyst from the
5-slot circular ring and marks it Investigating. Status updates push a `HistoryNode` onto the
stack, so `undoLastAlertAction()` can reverse them. Closing an alert advances the simulated clock
by 15 minutes and records the resolution time; the average resolution metric comes from the
closed alerts.

**Investigate.** For a suspicious IP the analyst can see its indexed events in chronological
order, the alerts linked to it, trie prefix matches, neighbours in the topology, a Dijkstra path
to any device, and the AVL-ordered suspicious timeline. The incident report is written to
`incident_<ip>.txt`.

**Analyse.** Analytics produce severity/rule counts, hourly activity, top alert IPs (max heap),
busiest devices (quick sort), average resolution time, and daily/weekly reports.

**Persist.** `saveAll` writes six text files (`devices`, `edges`, `events`, `rules`, `blacklist`,
`alerts`); `loadAll` reads them back, rebuilds all indexes and re-initialises the analyst ring.
The history stack is a session action log and is intentionally cleared on load.

**Replay.** In the GUI, every traced operation is recorded by the Displays page; selecting a
session and pressing Play replays e.g. an AVL rotation or a quick-sort partition one step at a
time on the TraceCanvas.

## 7. Building and running

### Console (Phase 1)

```powershell
g++ -std=c++17 -Wall -Wextra trace.cpp structures.cpp monitor.cpp main_console.cpp -o cyber_monitor.exe
.\cyber_monitor.exe
```

### GUI (Phase 2)

Needs CMake ≥ 3.21, a C++17 compiler and Qt 6 (Core, Gui, Widgets). On this machine the toolchain
lives under `C:\msys64\ucrt64`.

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
cmake -S gui -B gui/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build gui/build
.\gui\bin\SentinelGrid.exe
```

### Offscreen smoke test

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
.\gui\bin\SentinelGrid.exe --smoke test_outputs\gui_smoke
```

This cycles all nine pages, drives a scripted workflow, writes 19 PNG screenshots and a
`smoke_log.txt`, and exits 0. It is the fastest way to verify the GUI still works after a change.

## 8. How the code guide is organised

Each chapter in `docs/code/` covers a group of files with a table of line ranges. Every table row
gives a short verbatim snippet and a plain-English explanation; the ranges of each file cover
**every line** of that file exactly once (verified by `docs/code/verify_coverage.ps1`).
Line numbers refer to the files as committed.

> **Historical note:** the chapters in `docs/code/` were written against an earlier revision
> that still had the Qt 6 desktop GUI and the tracing/Displays feature. That GUI has since been
> replaced by the React web app in `vite-app/`, and tracing was removed from the C++ core. The
> chapters are kept as an archive of that design (their line numbers may no longer match the
> current tree). The web GUI is documented in `vite-app/README.md`.

| Chapter | Files | Focus |
|---|---|---|
| [01](code/01-monitor-h-trace.md) | `monitor.h`, `trace.h`, `trace.cpp` | The shared contract and the trace hook |
| [02](code/02-structures.md) | `structures.cpp` | Every hand-written data structure |
| [03](code/03-monitor.md) | `monitor.cpp` | Generator, rules, workflow, analytics, files |
| [04](code/04-main-console.md) | `main_console.cpp` | Console menus and the full demo |
| [05](code/05-gui-shell.md) | `gui/CMakeLists.txt`, `resources.qrc`, `main.cpp`, `MainWindow` | GUI build and application shell |
| [06](code/06-gui-common.md) | `UiCommon`, `GraphLayout`, `TraceCollector` | Shared GUI infrastructure |
| [07](code/07-widgets.md) | `gui/src/widgets/*` | Custom-painted and composite widgets |
| [08](code/08-dashboard-topology.md) | `DashboardPage`, `TopologyPage` | Overview + interactive graph |
| [09](code/09-events-detection.md) | `EventsPage`, `DetectionPage` | Event stream + rule tuning |
| [10](code/10-alerts-investigation.md) | `AlertsPage`, `InvestigationPage` | Workflow + investigation tools |
| [11](code/11-analytics-displays-system.md) | `AnalyticsPage`, `DisplaysPage`, `SystemPage` | Reports, trace replay, persistence |

**Suggested reading order:** this guide, then chapter 01 (the contract), then 02 and 03 (the core),
then 04 (console usage), then 05–11 (the GUI, page by page as needed).

## 9. Conventions used in the code guide

- Line ranges are 1-based and inclusive, e.g. `17–24`.
- Blank lines and standalone braces are grouped with neighbouring code so the coverage stays
  gapless; that does not mean they are interesting on their own.
- "Consumer" notes mention whether a function is used by the console, the GUI, or both.
- Complexity is given in terms of `n` events, `d` devices, `a` alerts, `k` trie keys.

## 10. Documentation index

| Document | Contents |
|---|---|
| `README.md` | Project summary, features, build instructions |
| `gui/README.md` | GUI-specific build/run/smoke instructions and page table |
| `docs/GUIDE.md` | This overview and reading order |
| `docs/REPORT.md` | Architecture, module design, complexity, limitations, future work |
| `docs/FLOWCHARTS.md` | Mermaid/ASCII flowcharts of the main flows |
| `docs/TEST_CASES.md` | Test plan with actual observed results |
| `docs/USER_MANUAL.md` | Complete menu walkthrough and worked examples |
| `docs/code/` | Exhaustive line-by-line code explanations |
