# Sentinel Grid — Project Report (Phase 1: Console Core)

> **Note:** this document was written for the Phase 1 console build. The verbose-trace option and the Qt desktop GUI it mentions have since been removed; the Phase 2 web GUI lives in `vite-app/`.


**Course:** Data Structures — End-Semester Project (Project 4)
**Title:** Cybersecurity Network Monitoring and Intrusion Detection Simulator
**Language:** C++17 · **Build:** `g++ -std=c++17 -Wall -Wextra structures.cpp monitor.cpp main_console.cpp -o cyber_monitor.exe`
**Data:** 100% simulated in memory; no real system is contacted.

---

## 1. Purpose and Scope

Sentinel Grid simulates the work of a small security operations centre monitoring a network:

1. maintain a **network topology** and simulate link cuts and device failures;
2. generate **1,200 simulated network events** over seven simulated days, including five planted
   suspicious patterns;
3. ingest events through a queue and build **IP and time indexes**;
4. evaluate **six transparent detection rules** to raise alerts, with duplicate suppression;
5. prioritize alerts in a **priority queue**, assign analysts round-robin, track statuses, and
   support **undo**;
6. let an analyst **investigate** an IP or device and export an incident report;
7. compute **security analytics**, produce daily/weekly reports, and **save/load** all state.

The project deliberately implements every required data structure by hand so that each one has a
real, visible job. STL containers and `<algorithm>` are not used in the core.

---

## 2. Architecture

```
                 +---------------------+
                 |     main_console    |   menus, input validation, formatting, full demo
                 +----------+----------+
                            | calls
                 +----------v----------+
                 |      monitor.cpp    |   domain logic (Developer B)
                 |  generator, rules,  |
                 |  alerts, workflow,  |
                 |  investigation,     |
                 |  analytics, files   |
                 +----------+----------+
                            | uses
                 +----------v----------+
                 |    structures.cpp   |   hand-written data structures (Developer A)
                 |  graph, hash, AVL,  |
                 |  queue, tries,      |
                 |  heaps, sorts, ring,|
                 |  history stack      |
                 +----------+----------+
                            | uses
                 +----------v----------+
                 |  monitor.h + trace  |   shared contract + silent tracing hook
                 +---------------------+
```

| File | Developer-style role | Responsibility |
|---|---|---|
| `monitor.h` | Shared contract | Constants, structs, extern globals, prototypes |
| `structures.cpp` | Developer A | All data structures (Modules 1–2 core, plus trie, heaps, ring, stack, sorts) |
| `monitor.cpp` | Developer B | Seeds, event generator, rules/detection, alert workflow, investigation, analytics, reports, persistence |
| `trace.h` / `trace.cpp` | Cross-cutting | `TraceRecord`, `TraceSink`, `setTraceSink`, `setTraceVerbose`, `traceBegin/trace/traceEnd` |
| `main_console.cpp` | Interface | Validated console menus, pagination, formatting, `runFullDemo` |

### Tracing design

Structures call `trace(structure, operation, action, label, index, value)` at meaningful steps
(discover/visit, probe, rotation, compare/swap, heap sift, analyst dequeue/enqueue, stack push/pop).
`trace()` is a near no-op unless verbose console output is enabled or a GUI collector is installed
with `setTraceSink()`. In Phase 1 the console can toggle verbose lines from **System → Toggle
verbose trace output**; the same hook will feed the Phase 2 **Displays** visualizer without changing
any core algorithm code.

### Core language constraints

- Headers included by core files: `<string>` (`monitor.h`, `trace.h`), `<iostream>` (`trace.cpp`),
  `<fstream>` (`monitor.cpp`). No `<vector>`, `<map>`, `<algorithm>`, `<sstream>`, `<cstring>`, etc.
- Fixed arrays with counters for storage; raw pointers for linked nodes; structs with short
  constructors; recursion for trees/tries/graph DFS/sorts.
- `main_console.cpp` is the only file with interactive I/O helpers.

---

## 3. Data Model

- **Time:** `int` minutes since Day 1 00:00; a week is `7 × 1440 = 10080` minutes; displayed as
  `D# HH:MM`.
- **Capacities:** `MAX_DEVICES 20`, `MAX_EVENTS 1500`, `MAX_ALERTS 300`, `HASH_SIZE 101`,
  `MAX_ANALYSTS 5`, `MAX_INDICATORS 30`, `TRIE_ALPHA 12` (`0-9`, `.`, `:`).
- **Event:** `id`, `srcIp`, `dstIp`, `srcDevice`, `dstDevice`, `time`, `type`, `service`,
  `severity`. Types: `login_failed`, `login_success`, `connection`, `service_access`,
  `file_access`. Severities: Low=1, Medium=2, High=3, Critical=4.
- **Devices (16 seeded):** `core-router`, `edge-switch-1`, `edge-switch-2`, `ws-01`…`ws-06`
  (`10.0.1.11`–`10.0.1.16`), `admin-pc` (`10.0.1.5`), `web-server`, `db-server`, `file-server`,
  `mail-server`, `dns-server`, `backup-server` (servers `10.0.2.x`).
- **Alert:** `id`, `eventId`, `eventIndex`, `srcIp`, `ruleId`, `severity`, `time` (event time),
  `status`, `analyst`, `raisedTime`, `resolvedTime`. Statuses: Open, Investigating, Resolved,
  False Positive.

### Deterministic event generator

A linear congruential generator seeded with `20261223u` produces the same 1,200 events every run.
Every call to `generateEvents()` resets the event array, queue, hash table, AVL tree, observed-IP
trie, and alerts. Planted patterns (for 1,200 events):

| # | Pattern | Source | Target | When | Events | Type / service |
|---|---|---|---|---|---|---|
| 1 | Failed-login burst | `203.0.113.66` | `web-server` | D2 02:00 + 0–14 min | 40 | `login_failed` |
| 2 | Connection flood | `198.51.100.23` | `web-server` | D4 14:00 + 0–9 min | 50 | `connection` |
| 3 | Restricted-service attempts | `192.0.2.77` | `db-server` | D5 03:00 + 0–29 min | 12 | `service_access` (`telnet`/`rdp`/`sql`) |
| 4 | Scattered blacklisted-IP activity | `203.0.113.66` | `web-server` | D2, D3, D5, D6 daytime | 8 | mixed, two with `rdp` |
| 5 | Unusual internal SQL access | `ws-03` (`10.0.1.13`) | `db-server` | D6 11:00 + 0–19 min | 10 | `service_access` (`sql`) |
| — | Baseline benign-looking traffic | workstations / benign external IPs | servers | random over 7 days | 1,080 | random type |

After generation, `mergeSortEvents()` orders the array chronologically (time, then id) and
`enqueueAllEvents()` fills the linked FIFO queue. The user processes the queue with
**Events → Process incoming event queue**, which dequeues each event once, inserts it into the hash
table under both source and destination IP, into the time AVL tree under its timestamp, and inserts
both IPs into the observed-IP trie. Events acquire their final IDs at creation, so array position
after sorting is not equal to ID; lookup by ID uses linear search.

---

## 4. Modules in Detail

### Module 1 — Network Topology (adjacency list)

- `devices[]` holds `Device {id, ip, type, online, head}`; each `AdjNode {to, latency, active,
  next}` is one undirected link (two adjacency entries).
- Operations: `addDevice` (rejects duplicate id/IP, blank characters, full table), `removeDevice`
  (removes node and all incident links), `addLink`/`addLinkByIndex` (rejects self-link,
  duplicate, bad latency, unknown index), `removeLink`, `setLinkActive`, `setDeviceOnline`.
- Traversals ignore **offline devices** and **cut links**:
  - **BFS** from a source returns hop counts, parents, visit order.
  - **DFS** from a source returns preorder and parents.
  - **Dijkstra** (array-based selection, `O(V²)`) returns distances, parents, settlement order;
    `buildPath()` reconstructs the path from parents.
  - **Prim** (array-based, no Kruskal) returns `|online|-1` edges when connected; on a disconnected
    graph it returns the edges of the component containing the start device and the UI reports how
    many online devices are covered.
- Default topology: 16 devices, 18 links, all links active, all devices online.

### Module 2 — Events, Hash Table, AVL Tree, Queue, Sorts/Searches

- **Linked FIFO queue:** `enqueueEvent`, `dequeueEvent`, `queueClear`, `queueSize`.
- **Separate-chaining hash table:** `hashTable[101]` buckets of `HashEntry {key, events,
  alertCount, next}`; `EventPtr` linked lists store event indices. `hashInsertEvent` appends at
  the head; lookups return the chain entry. `hashIpIndex` uses a polynomial rolling hash over the
  IP characters modulo 101. `hashMaxChainLength`, `hashUsedBuckets`, `hashRemoveIp`,
  `hashClearAlertCounts` support inspection and cleanup.
- **Time-indexed AVL tree:** one node per distinct timestamp; insertion of an equal timestamp
  prepends an `EventPtr` cell to that node's list without changing the tree shape, so duplicate
  timestamps are preserved. Rotations follow Assignment 3 style; height of `NULL` is `-1`, leaf is
  `0`. Deletion removes one list cell; only when the list becomes empty is the node removed and
  rebalanced. `avlRange(t1, t2)` returns event indices in chronological in-order.
- **Merge sort:** sorts the events array by `(time, id)` in `O(n log n)`.
- **Binary search:** `lowerBoundTime` / `upperBoundTime` locate a time window in the sorted array.
- **Linear search:** `linearSearchEventById` scans the sorted event array for an ID.
- **Observed-IP trie:** every observed source/destination IP is inserted during queue processing;
  prefix search lists observed IPs starting with a prefix.

### Module 3 — Detection

Rules are stored in `rules[6]` with threshold, window, severity, and enabled flag, and can be
listed/configured from the **Detection** menu. Duplicate suppression interval is configurable
(default 5 simulated minutes).

| Rule | Trigger | Default parameters | Severity |
|---|---|---|---|
| R1 Suspicious IP indicator | Source IP matches a suspicious indicator in `suspiciousTrie` (stored indicator is a prefix of the IP) | indicator list: `203.0.113.66`, `198.51.100.`, `192.0.2.77` | High |
| R2 Repeated failed logins | Number of `login_failed` events from one source IP inside the window ending at the current event ≥ threshold | 8 events in 10 minutes | High |
| R3 Connection flood | Number of `connection` events from one source IP inside the window ≥ threshold | 25 events in 10 minutes | Critical |
| R4 Restricted service access | `service_access` to `telnet`, `rdp`, or `sql` | single event | High |
| R5 Unusual internal communication | Source device ID starts with `ws-`, destination device is `db-server`, service is `sql` | single event | Medium |
| R6 High event frequency | Any event type from one source IP inside the window ≥ threshold | 30 events in 30 minutes | Low |

`runDetection()` resets alerts, processes the queue if needed, then scans events chronologically.
For each event, every enabled rule is evaluated; `createAlert(eventIndex, ruleIndex)` checks
duplicate suppression: if an earlier alert exists with the same rule ID and source IP and
`event.time - earlier.time <= duplicateInterval`, the alert is suppressed and
`suppressedAlertCount` increments. Otherwise the alert is created, added to the hash entry's
`alertCount`, and pushed onto the alert min-heap. Indicator add/remove keeps `suspiciousList[]` and
`suspiciousTrie` in sync (duplicates rejected; removal prunes unused trie nodes).

### Module 4 — Alert Management and Workflow

- **Priority ordering** (`alertComesFirst`): higher severity first; for equal severity, earlier
  event time; then lower alert ID. The heap is a binary min-heap under this comparator.
- **`processNextAlert()`:** pops the top, skips stale entries (not Open), dequeues the next analyst
  from the circular queue (`analystRingNext()`), sets status Investigating and the analyst, pushes
  a history record, and returns the alert index.
- **`updateAlertStatus()`:**
  - → Open: analyst reset to `-1`, `resolvedTime = -1`;
  - → Investigating: assigns the next analyst if none; clears `resolvedTime`;
  - → Resolved / False Positive: advances the simulated analyst clock `simNow += 15` and records
    `resolvedTime = simNow`.
  Every accepted change pushes a record on the history stack and rebuilds the open-alert heap.
- **`undoLastAlertAction()`:** pops the top history record and restores the alert's previous
  status, analyst, and resolved time, then rebuilds the heap.
- **Escalation view:** lists unresolved (Open or Investigating) alerts and prints simulated
  escalation notifications for unresolved High/Critical alerts.
- **Analyst ring:** `analystRing[5]` with `front`, `rear`, `count`; `analystRingNext()` dequeues
  the front analyst and enqueues the same value at the rear, wrapping with `% MAX_ANALYSTS`.
- **History stack:** singly linked list of `HistoryNode`; top-first display.

### Module 5 — Network Investigation

- Per-IP activity via hash lookup (`203.0.113.66` has 48 events; alerts linked come from the hash
  entry's `alertCount`).
- IP prefix search via the observed-IP trie (e.g. `10.0.1.` matches 7 observed IPs).
- Adjacency view of a device and count of events where it is source or destination.
- Path trace between two devices/IPs using Dijkstra (`ws-04 → web-server`: 6 ms normally, 8 ms via
  core-router after cutting `db-server ↔ web-server`).
- Suspicious timeline: AVL in-order range over the full week, filtered to events whose source is a
  suspicious indicator match or whose service is restricted (120 events with default data).
- Incident report file `incident_<safe-ip>.txt`: subject, suspicious match, indexed event count,
  linked alerts, first/last seen, alert details, chronological event history.

### Module 6 — Security Analytics

- **Top alert-generating IPs:** all hash entries with `alertCount > 0` are built into a max heap
  (`RankItem` ordered by score descending, name ascending); popping yields ranks.
- **Severity and rule counts** over all alerts.
- **Device event volume:** each device's count of events where it is source or destination is
  ranked with quick sort (last-element pivot, descending score / ascending name).
- **Hourly activity:** 24 buckets aggregated across the week; console renders proportional bars.
- **Average resolution time:** mean of `resolvedTime - raisedTime` over alerts with status Resolved
  or False Positive and `resolvedTime >= 0`; `-1` if no closed alerts.
- **Alerts sorted by severity:** indices into `alerts[]` sorted with insertion sort using the same
  severity/time/ID ordering.
- **Daily report** (`report_daily_D<day>.txt`): events on that simulation day by type and severity,
  alerts whose event time falls on that day, global severity/rule alert counts, suppressed count.
- **Weekly report** (`report_weekly.txt`): totals, severity/rule/status counts, average resolution
  time, top alert IPs, device volumes, hourly histogram.

### Persistence

`saveAll()` writes `devices.txt`, `edges.txt` (each undirected link once), `events.txt`, `rules.txt`
(duplicate interval + rules), `blacklist.txt` (indicators), `alerts.txt` (counts, suppressed count,
`simNow`, and each alert). `loadAll()` validates counts and ranges while reading, rebuilds the
graph, rules and indicators (and `suspiciousTrie`), resets events, calls
`rebuildIndexesFromEvents()` to rebuild hash/AVL/observed-IP trie, restores alerts and their
`alertCount` in a clean hash state, rebuilds the alert heap, and re-initializes the analyst ring.
Missing files or malformed records produce a clear message and leave the operation failed rather
than crashing. The history stack is a session log and is cleared on load.

---

## 5. Complexity Summary

Let `V` = devices (≤20), `E` = links, `N` = events (1,200), `T` = distinct timestamps (≤N),
`A` = alerts, `I` = indexed IP entries (22), `L` = IP string length, `W` = events inside a rule
window, `K` = local list length.

| Operation | Time | Notes |
|---|---|---|
| Graph lookup by ID/IP | `O(V)` | linear scan of fixed array |
| Add/remove device, add/remove link | `O(V + degree)` | list splicing |
| BFS / DFS | `O(V + E)` | adjacency list |
| Dijkstra / Prim | `O(V²)` | array selection (simple, deterministic at V ≤ 20) |
| Hash insert/find/remove | `O(L + K)` average | separate chaining, 101 buckets |
| Queue enqueue/dequeue | `O(1)` | linked FIFO |
| AVL insert/remove | `O(log T)` / `O(log T + K)` | `K` = cells sharing the timestamp |
| AVL range | `O(log T + M)` | `M` = reported events |
| Merge sort events | `O(N log N)` | stable-friendly divide and conquer |
| Binary search bounds | `O(log N)` | array sorted by time |
| Linear search by ID | `O(N)` | IDs not in array order |
| Trie insert / prefix test / remove | `O(L)` | prefix enumeration adds output size |
| `runDetection()` | worst `O(N(W + A))`, typical `O(N·W + alerts·A)` | backward window scans + duplicate check over alerts |
| Alert heap push / pop | `O(log A)` | rebuild after status change `O(A log A)` |
| Process next alert | `O(log A)` | plus circular-queue `O(1)` |
| History push / pop / undo | `O(1)` / `O(1)` + `O(A log A)` rebuild | linked stack |
| Analyst ring next | `O(1)` | circular queue |
| Max-heap build + top-k | `O(I) + O(k log I)` | ranking IPs |
| Quick sort devices | average `O(V log V)`, worst `O(V²)` | `V ≤ 20` |
| Insertion sort alerts | `O(A)` best, `O(A²)` worst | simple and stable for the display |
| Incident report | `O(A + events_for_ip)` | after hash lookup |
| Daily report | `O(N + A)` | |
| Weekly report | `O(N + A log A + V log V)` | |
| Save / load | `O(N + A)` writes; load rebuilds indexes `O(N log T)` | text files |

Memory: `O(V + E + N + T + A + total trie nodes)`.

---

## 6. Testing

The full test plan with actual observed outputs is in [`TEST_CASES.md`](TEST_CASES.md). Summary of
verified behaviour:

- Clean build with `-Wall -Wextra`; 0 errors, 0 warnings.
- Topology edits, duplicate rejection, failure/link-cut rerouting (6 ms → 8 ms), Prim
  disconnected reporting (13 of 15 online devices covered when core-router is offline).
- Queue processing of 1,200 events; hash table 22 IP entries in 19 used buckets with longest chain
  2; AVL 1,068 timestamp nodes, height 10; duplicate-timestamp deletion keeps the node; AVL window
  reflects the deletion while the array-based binary search still sees the event.
- Default detection: 34 alerts, 201 duplicates suppressed; severity Low 2, Medium 3, High 28,
  Critical 1; rule counts R1 17, R2 2, R3 1, R4 9, R5 3, R6 2.
- Priority queue yields Critical flood first, then High failed-login alerts; analyst ring assigns
  Ayesha Khan → Bilal Ahmed → Sara Iqbal; undo restores status/analyst; history stack tracks every
  accepted action; average resolution computes 37 simulated minutes after four closures.
- Investigation views and incident report file verified; persistence round-trip and malformed-file
  rejection verified; empty-state and invalid-input messages verified.
- Scripted full demonstration completes all 8 steps.

---

## 7. Limitations

- **Simulated by design:** no packet capture, sockets, or real host telemetry.
- **Fixed capacities:** 20 devices, 1,500 events, 300 alerts, 101 hash buckets, 30 indicators; the
  menus report when a limit is reached.
- **Simple duplicate-check scan:** `createAlert` scans existing alerts linearly, and rule windows
  scan events backwards; at 1,500 events this is fast, but asymptotic worst case is quadratic.
- **IP strings are not full IPv4 validators:** the trie accepts digits, `.` and `:`; the topology
  only rejects empty or whitespace-containing IDs/IPs. This matches the simulated scope.
- **Daily report alert severity/rule tables are global** (the day-specific alert figure is the
  count of alerts whose event time lies on that day); weekly report is global by design.
- **Hourly activity** aggregates all seven days into 24 hour buckets.
- **Analyst clock model:** `raisedTime` is 0 (detection reset time); each closure adds 15 simulated
  minutes; resolution time is measured in this simulated clock, not real world time.
- **History stack and analyst ring position are not persisted**; loading restores alerts and
  re-initializes the ring and clears the stack.
- **Quick sort** uses the last element as pivot, so a sorted input is its worst case (irrelevant
  for 16 devices but noted for completeness).
- **Tracing:** console verbose trace prints text lines only; no graphical replay in Phase 1.
- **Phase 2 GUI** (Qt 6 desktop app, custom topology map, interactive pages, Displays trace
  visualizer, bundled Inter/JetBrains Mono fonts) is not part of this build.

---

## 8. Future Work

1. **Qt 6 GUI (Phase 2):** dashboard, interactive topology map, alert workflow cards, investigation
   pages, analytics charts, and a **Displays** trace visualizer that installs a `TraceSink` via
   `setTraceSink()` to animate BFS/DFS/Dijkstra/Prim, hash probes, AVL rotations, heap sifts, and
   sorting steps. Bundle Inter and JetBrains Mono (with OFL licenses) under `gui/fonts/`.
2. **Detection optimizations:** keep the last alert time per `(rule, IP)` in a small table to make
   duplicate suppression `O(1)`; use a sliding frequency map for windows instead of backward scans.
3. **Persistence improvements:** include the history stack, analyst ring position, and rule
   descriptions in the save files; add a binary or JSON format and an integrity checksum.
4. **Input hardening:** strict IPv4 parsing and CIDR-prefix support, configurable generator seed
   and event count from the menu.
5. **More analytics:** per-day hourly heat map, per-device alert counts, export to CSV.
6. **Automated test harness:** a non-interactive mode plus assertion-based test runner for CI.

---

## 9. How the Project Meets the Assignment Requirements

| Requirement | Where |
|---|---|
| C++ only; core uses limited headers; no STL containers/classes/templates/smart pointers | `monitor.h`, `structures.cpp`, `monitor.cpp`, `trace.h`, `trace.cpp` |
| Fixed-size arrays with counters; dynamic insert/delete/search/update | All modules; see `MAX_*` constants |
| Validate input, handle duplicates, empty structures, invalid operations, malformed files | Console input helpers; duplicate checks in devices/links/indicators; empty-state messages; `loadAll` validation |
| 1,200 simulated events with planted suspicious patterns | `generateEvents()` in `monitor.cpp` |
| Adjacency list with BFS, DFS, Dijkstra, Prim | `structures.cpp` Module 1 |
| Hash table with collision handling | `structures.cpp` (separate chaining) |
| Trie | `structures.cpp` (`ipTrie`, `suspiciousTrie`) |
| Time-indexed AVL with duplicate timestamps | `structures.cpp` (`TimeNode` + `EventPtr` list) |
| Min-heap / priority queue, max heap | `structures.cpp` (alert heap, `RankItem` heap) |
| Linked queue, circular queue, stack | `structures.cpp` (event queue, analyst ring, history stack) |
| Merge sort, quick sort, insertion sort | `structures.cpp` / used by events, devices, alerts |
| Linear, binary, hash, trie searches | event ID, time bounds, IP activity, IP prefix |
| Persistence to files | `saveAll`, `loadAll`, reports in `monitor.cpp` |
| Console demo | `runFullDemo()` in `main_console.cpp` |
