# Sentinel Grid — Cybersecurity Network Monitoring & Intrusion Detection Simulator

**Data Structures End-Semester Project (Project 4)** · Phase 1: console core · Phase 2: Qt 6 desktop GUI

A self-contained C++17 simulator that models a small monitored network, generates **1,200 simulated
security events** (including planted attack patterns), indexes and searches them with hand-written
data structures, runs transparent rule-based intrusion detection, prioritizes alerts, walks analysts
through an alert workflow, and produces investigation/security reports.

> **Simulated data only.** The program never contacts a real network, host, or security tool. All
> IP addresses, devices, events, and alerts are fabricated in memory.

---

## What is implemented

| Module | Purpose | Main data structures |
|---|---|---|
| 1. Network topology | 16-device simulated LAN/WAN graph; add/remove devices and links; simulate failures and link cuts; BFS, DFS, Dijkstra, Prim | Adjacency list of linked nodes, fixed arrays with counters |
| 2. Events & indexes | Deterministic generation of 1,200 events, FIFO queue ingestion, chronological sorting, IP and time indexes, searching/filtering | Linked queue, merge sort, separate-chaining hash table, time-indexed AVL tree with per-timestamp linked list, linear search, binary search |
| 3. Detection | Six configurable rules with thresholds, windows, duplicate suppression, and suspicious IP/prefix indicator management | Trie (suspicious indicators + observed IPs) |
| 4. Alert workflow | Min-heap priority queue, analyst round-robin, status updates, undo, escalation report | Priority queue, circular queue, history stack, insertion sort |
| 5. Investigation | Per-IP activity, prefix lookup, neighbor view, path trace, suspicious timeline, incident report | Hash table, trie, adjacency list, Dijkstra, AVL tree |
| 6. Analytics & reports | Top alert IPs, severity/rule counts, busiest devices, hourly activity, average resolution time, daily/weekly reports | Max heap, quick sort, insertion sort |
| System | Save/load all data to text files, reload defaults, verbose trace toggle | File persistence |

### Required data structures — where each one does real work

- **Adjacency-list graph** — topology, BFS/DFS reachability, Dijkstra shortest paths, Prim minimum spanning tree.
- **Separate-chaining hash table** (`HASH_SIZE = 101`) — IP → linked list of event indices and linked alert counts.
- **Time-indexed AVL tree** — distinct timestamps as nodes; events sharing a timestamp live in a linked list on that node.
- **Tries** — `suspiciousTrie` stores suspicious IPs/prefixes for indicator matching; `ipTrie` stores every observed IP for prefix search.
- **Min-heap priority queue** — open alerts ordered by severity (higher first), event time (earlier first), alert ID (lower first).
- **Max heap** — ranks IP addresses by alert count.
- **Linked FIFO queue** — all generated events wait here until processed into the hash table, AVL tree, and tries.
- **Circular queue** — simulated analyst round-robin assignment.
- **Linked stack** — undoable alert investigation history.
- **Sorts** — merge sort (events by time then id), quick sort (device event-volume ranking), insertion sort (alerts by severity).
- **Searches** — linear search (event by ID), binary search (event time window bounds), hash search (IP activity), trie search (IP prefix).

Core implementation files (`monitor.h`, `structures.cpp`, `monitor.cpp`, `trace.h`, `trace.cpp`) use
only fixed arrays, raw pointers, structs with small constructors, recursion, and `<iostream>`,
`<string>`, `<fstream>`. No STL containers, no `<algorithm>`, no classes/templates/smart pointers.

---

## Files

| File | Role |
|---|---|
| `monitor.h` | Shared constants, structs, globals, and function prototypes |
| `structures.cpp` | Graph, hash table, AVL tree, queue, tries, heaps, sorts, analyst ring, history stack |
| `monitor.cpp` | Seeded topology data, event generator, detection rules, alert workflow, investigation/analytics, reports, persistence |
| `trace.h`, `trace.cpp` | Lightweight trace hook (`TraceRecord`, `TraceSink`) used for step-by-step operation recording; silent by default |
| `main_console.cpp` | Console menus, input validation, formatting, full demonstration |
| `gui/` | Phase 2 Qt 6 Widgets application (see `gui/README.md`) |
| `docs/REPORT.md` | Architecture, module design, limitations, future work |
| `docs/FLOWCHARTS.md` | System and algorithm flowcharts |
| `docs/TEST_CASES.md` | Test cases with actual observed results |
| `docs/USER_MANUAL.md` | Step-by-step usage guide and menu reference |

**Phase 2** adds the Qt 6 desktop GUI in `gui/`: nine interactive pages (Dashboard, Topology,
Events, Detection, Alerts, Investigation, Analytics, **Displays**, System), a hand-painted topology
map, and a Displays trace visualizer that installs a collector through `setTraceSink()` and replays
every recorded data-structure operation step by step. The GUI links the same core files unchanged.
See [`gui/README.md`](gui/README.md) for build and run instructions.

---

## Build and run

Requires a C++17 compiler (tested with MSYS2 MinGW-w64 `g++ 16.2`, Windows).

```powershell
g++ -std=c++17 -Wall -Wextra trace.cpp structures.cpp monitor.cpp main_console.cpp -o cyber_monitor.exe
.\cyber_monitor.exe
```

Linux/macOS:

```bash
g++ -std=c++17 -Wall -Wextra trace.cpp structures.cpp monitor.cpp main_console.cpp -o cyber_monitor
./cyber_monitor
```

The build is clean with `-Wall -Wextra`. Run the program from any directory; save files and
generated reports are written to the current working directory.

### Quick first run

1. Choose `2` (Events and indexes) → `1` to generate 1,200 events → `2` to process the queue → `0` to go back.
2. Choose `3` (Detection) → `7` to run detection.
3. Choose `4` (Alerts) → `2` to peek at the top alert, `3` to process it.
4. Choose `8` on the main menu to watch the complete scripted demonstration at any time.

---

## Generated data files (working directory)

| File | Written by | Content |
|---|---|---|
| `devices.txt`, `edges.txt` | Save | Topology state including offline devices and cut links |
| `events.txt` | Save | All events (service stored as `-` when empty) |
| `rules.txt` | Save | Duplicate interval + six rule thresholds/windows/severities/enabled flags |
| `blacklist.txt` | Save | Suspicious IP/prefix indicators |
| `alerts.txt` | Save | Alert state, suppressed count, simulated clock |
| `incident_<ip>.txt` | Investigation | Alerts linked to an IP + chronological event history |
| `report_daily_D<day>.txt` | Analytics | One-day event/alert breakdown |
| `report_weekly.txt` | Analytics | Overall severity/rule/status counts, top IPs, device volumes, hourly activity |

The history stack is a session action log and is intentionally cleared on load; open-alert priority
is rebuilt from the loaded alerts.

---

## Documentation

- [`docs/REPORT.md`](docs/REPORT.md) — architecture, data structure choices, complexity, limitations, future work
- [`docs/FLOWCHARTS.md`](docs/FLOWCHARTS.md) — Mermaid and ASCII flowcharts of the main flows
- [`docs/TEST_CASES.md`](docs/TEST_CASES.md) — test plan with actual captured results
- [`docs/USER_MANUAL.md`](docs/USER_MANUAL.md) — complete menu walkthrough and worked examples
