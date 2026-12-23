# Sentinel Grid

## Cybersecurity Network Monitoring & Intrusion Detection Simulator

**Complete project documentation** · Data Structures end-semester project (Project 4)

**Language:** C++17 (core + console) and TypeScript/React 19 (web GUI) · **Data:** 100% simulated
in memory · **Seed:** `20261223u` · **Default run:** 1,200 events → 34 alerts, 201 suppressed

> **Simulated data only.** Sentinel Grid never opens a socket, scans a host or contacts a real
> security tool. Every device, IP address, event, alert and analyst is fabricated by a seeded
> random generator, so every run produces exactly the same results.

---

## Table of contents

1. [What the project is](#1-what-the-project-is)
2. [What it does](#2-what-it-does)
3. [How it works: the full pipeline](#3-how-it-works-the-full-pipeline)
4. [The data model](#4-the-data-model)
5. [The 1,200-event generator](#5-the-1200-event-generator)
6. [Detection rules](#6-detection-rules)
7. [The alert workflow](#7-the-alert-workflow)
8. [Every data structure, and where it does real work](#8-every-data-structure-and-where-it-does-real-work)
9. [The codebase, file by file](#9-the-codebase-file-by-file)
10. [The console application](#10-the-console-application)
11. [The web application](#11-the-web-application)
12. [Building and running](#12-building-and-running)
13. [Testing and verified results](#13-testing-and-verified-results)
14. [Limitations and future work](#14-limitations-and-future-work)

---

## 1. What the project is

Sentinel Grid is a simulator of a small Security Operations Centre (SOC). It models a monitored
network, produces a week of security events (including planted attacks), indexes them, applies
transparent detection rules, prioritises the resulting alerts, lets analysts work them, and
produces investigation and summary reports.

The academic point is that **every data structure is implemented by hand** in the C++ core and
does a real job in that pipeline: there are no STL containers and no `<algorithm>` in the core.

The project ships with two front ends over the same design:

- a **console application** (`main_console.cpp`) that exposes every module through numbered
  menus and a scripted full demonstration;
- a **web application** (`vite-app/`) built with React 19, TypeScript, Tailwind CSS 4 and
  shadcn/ui, containing a faithful TypeScript port of the same simulation and nine interactive
  pages.

## 2. What it does

- Maintains a **16-device simulated network** (routers, switches, workstations, servers) with 18
  weighted links; devices can fail and links can be cut.
- Generates **1,200 security events over seven simulated days**, mixing ordinary traffic with
  five planted suspicious patterns.
- Ingests events through a **FIFO queue** and indexes them by IP address, by timestamp and by IP
  prefix.
- Evaluates **six transparent detection rules** and suppresses duplicate alerts.
- Keeps alerts in a **priority queue** ordered by severity, event time and id.
- Supports an analyst **workflow**: assign, investigate, resolve, mark false positive, reopen,
  undo, and escalation notifications.
- Supports **investigation**: all activity for an IP, prefix search, neighbours, shortest path,
  suspicious timeline, incident report.
- Produces **analytics**: top alert-generating IPs, device volumes, severity/rule counts, hourly
  activity, average resolution time, daily and weekly reports.
- **Persists** everything to plain text files and loads it back.
- Provides a **step-by-step dry-run visualiser** in the web UI for the core structures.

## 3. How it works: the full pipeline

```
  topology ──► generator ──► FIFO queue ──► hash table
  (graph)      (1,200        (linked)         AVL time index
               events)                       observed-IP trie
                                                 │
                                                 ▼
  reports ◄── analytics ◄── alert workflow ◄── detection rules
  files       (heaps,       (priority queue,   (six rules, trie of
              sorts)        analyst ring,      suspicious indicators,
                            history stack)    duplicate suppression)
```

1. **Topology.** `initTopology()` builds 16 devices and 18 undirected links as an adjacency list.
   Traversals (BFS, DFS, Dijkstra, Prim) ignore offline devices and cut links.
2. **Generation.** `generateEvents(1200)` resets every derived structure, seeds the RNG and emits
   1,080 baseline events plus 120 planted ones, then merge-sorts by (time, id) and enqueues all
   events.
3. **Ingestion.** `processEventQueue()` dequeues each event and inserts both IPs into the hash
   table and the observed-IP trie, and the timestamp into the AVL tree.
4. **Detection.** `runDetection()` drains any pending queue work, then scans events in order,
   evaluating the six rules. Each candidate alert passes duplicate suppression before being
   stored and pushed into the priority queue.
5. **Response.** `processNextAlert()` pops the most urgent Open alert, assigns the next analyst
   from the circular ring and marks it Investigating. Status changes are recorded on the history
   stack, and closing an alert advances the simulated clock by 15 minutes.
6. **Investigation & analytics.** Per-IP lookups, prefix searches, paths, timelines and rankings
   feed the reports.
7. **Persistence.** Six text files hold the complete state; loading validates them and rebuilds
   every index.

## 4. The data model

| Entity | Where | Key fields |
|---|---|---|
| `Device` | topology | id, IP, type (router/switch/workstation/server), online flag, adjacency-list head |
| `AdjNode` | topology | destination index, latency (ms), active flag, next |
| `Event` | events | id, source/destination IP and device, time (minutes since Day 1 00:00), type, service, severity |
| `Rule` | detection | id, name, description, threshold, window, severity, enabled |
| `Alert` | workflow | id, event id/index, source IP, rule id, severity, event time, status, analyst, raised/resolved time |
| `HashEntry` | index | IP key, linked list of event indices, alert count, chain pointer |
| `TimeNode` | index | timestamp, height, linked list of events, left/right |
| `TrieNode` | index | 12 children (0–9, `.`, `:`), end-of-key flag |
| `HistoryNode` | workflow | action, alert id, old/new status, analyst, resolved time, simulated clock, next |

Time is an `int` count of minutes since Day 1 00:00 and is displayed as `D# HH:MM`. The simulated
week is 10,080 minutes.

## 5. The 1,200-event generator

The generator is deterministic: one 32-bit LCG (`state = state * 1103515245 + 12345`), seeded with
`20261223u`, and only the upper 15 bits are used. Calling it twice with the same count produces
identical events.

| Group | Count at 1,200 | What it simulates |
|---|---|---|
| Baseline traffic | 1,080 | Weighted mix of connections, logins, file and service access from workstations or benign external IPs to servers, spread across the week |
| Pattern 1 | 40 | Failed-login burst from `203.0.113.66` to web-server within 15 min on Day 2 02:00 |
| Pattern 2 | 50 | Connection flood from `198.51.100.23` within 10 min on Day 4 14:00 |
| Pattern 3 | 12 | telnet/rdp/sql attempts from `192.0.2.77` to db-server on Day 5 03:00 |
| Pattern 4 | 8 | Scattered activity from the blacklisted IP over days 2, 3, 5 and 6 |
| Pattern 5 | 10 | ws-03 talking SQL directly to db-server on Day 6 11:00 |

The planted counts scale proportionally with the requested total, so `generateEvents(n)` always
produces exactly `n` events for any `n` in `[100, 1500]`.

## 6. Detection rules

| Rule | Trigger | Severity | Default |
|---|---|---|---|
| R1 Suspicious IP indicator | Source IP matches an indicator or prefix in the suspicious trie | High | single event |
| R2 Repeated failed logins | ≥ 8 failed logins from one source IP in 10 min | High | threshold rule |
| R3 Connection flood | ≥ 25 connections from one source IP in 10 min | Critical | threshold rule |
| R4 Restricted service access | telnet, rdp or sql service access | High | single event |
| R5 Unusual internal communication | `ws-*` (not admin-pc) → db-server using sql | Medium | single event |
| R6 High event frequency | ≥ 30 events of any type from one source IP in 30 min | Low | threshold rule |

Rules are editable (enabled flag, threshold, window) from the console menu and the web Detection
page.

**Duplicate suppression:** when a rule would raise another alert for the *same source IP* within
`duplicateInterval` minutes (default 5) of an existing alert from that rule, it is counted as
*suppressed* instead of created. This is why the default run reports 34 alerts and 201 suppressed
duplicates.

**Default result:** 34 alerts — Low 2, Medium 3, High 28, Critical 1. The most urgent alert is
#14, Critical, R3 connection flood from `198.51.100.23`.

## 7. The alert workflow

Alerts are ordered by a single predicate (`alertComesFirst`): **higher severity first**, then
**earlier event time**, then **lower alert id**. A binary min-heap over alert indices implements
the priority queue.

- **Process next:** pops heap entries until a valid Open alert is found, assigns the next analyst
  from the 5-slot circular queue, marks it Investigating and pushes a history entry.
- **Status update:** Open / Investigating / Resolved / False Positive. Assigning Investigating
  gives an analyst if needed. Closing (Resolved or False Positive) advances `simNow` by 15
  minutes and stores `resolvedTime`. Reopening clears both.
- **Undo:** pops the history stack and restores status, analyst, resolved time **and the
  simulated clock**.
- **Average resolution:** mean of `resolvedTime - raisedTime` over closed alerts, or "no closed
  alerts yet".
- **Escalation watch:** every unresolved High/Critical alert produces a simulated escalation
  notification.

## 8. Every data structure, and where it does real work

The C++ core implements each structure by hand (`structures.cpp`). The table below is the
"where is this used" answer for every one of them.

### 8.1 Adjacency-list graph (topology)

`Device` stores `AdjNode *head`; each `AdjNode` holds the neighbour's index, the link latency, an
active flag and the next pointer. Undirected links are two nodes, one in each endpoint's list.

**Operations:** add/remove device, add/remove link, cut/restore link, fail/restore device,
degree counting, online counts.

**Algorithms built on it:**

| Algorithm | What it does | Complexity |
|---|---|---|
| BFS | Reachability, hop distances, parents, visit order | O(V + E) |
| DFS | Recursive preorder traversal, parents | O(V + E) |
| Dijkstra | Shortest-latency path (array-scan selection, no STL heap) | O(V² + E) |
| Prim | Minimum-latency spanning tree over online devices | O(V² + E) |
| Path builder | Reconstructs `src -> ... -> dst` from the parent array | O(path length) |

**Real jobs:** the topology page (edit and simulate failures), shortest-path and MST demos,
connectivity checks, and the "neighbours" view of the investigation.
**Why it is a true adjacency list:** each vertex owns a linked list of exactly its incident
edges, so iterating a vertex's neighbours is O(degree), and memory is O(V + E).

### 8.2 Hash table with separate chaining

`HashEntry *hashTable[101]`, each bucket a linked list of entries; each entry holds an IP key, a
linked list of event indices (`EventPtr`) and a linked alert count.

- Hash function: DJB2-style, `h = h * 33 + c` starting from 5381, modulo the prime 101.
- Operations: insert event, find IP, count events, remove IP, increment alert count, clear,
  clear alert counts, longest chain, used buckets.

**Complexity:** O(1) average lookup/insert, O(chain) worst case.
**Real jobs:** per-IP activity in the investigation and events pages, the "alerts linked to this
IP" counts, top-IP rankings (the max heap reads the alert counts), and the 22-IP/19-bucket
diagnostics.

### 8.3 Time-indexed AVL tree

One node per **distinct timestamp**. Events sharing a minute are kept in the node's linked
`EventPtr` list, so duplicate timestamps never duplicate keys. Each node caches its height, and
every insert/remove rebalances with the four standard rotations.

**Operations:** insert (event at time), remove (one event from one time), find time, in-order
range query `[t1, t2]`, clear, node count.
**Complexity:** O(log n) per insert/remove, O(log n + k) for a range returning k events.
**Real jobs:** chronological suspicious timeline, range queries for the event page, and the live
"1,068 nodes, height 10" diagnostics.

### 8.4 Tries

`TrieNode` has a fixed array of 12 children covering `0–9`, `.` and `:`.

- **Observed-IP trie (`ipTrie`):** every IP seen in processed events (source and destination).
  Supports prefix search, e.g. `10.0.1.` → all workstation IPs, with key/node counts.
- **Suspicious-indicator trie (`suspiciousTrie`):** stores indicators that may be prefixes
  (`198.51.100.`). `trieContainsPrefix` answers "is any stored key a prefix of this IP?" in
  O(length), which is exactly rule R1.

**Complexity:** O(L) insert/search/remove where L is the key length, independent of how many keys
are stored.
**Real jobs:** R1 matching, prefix investigation, and the indicator editor (add/remove with
pruning).

### 8.5 Min-heap priority queue (alerts)

A binary heap of alert indices ordered by `alertComesFirst`. Push sifts up, pop sifts down,
peek returns the root. A rebuild function reconstructs it from all Open alerts after bulk
changes.

**Complexity:** O(log n) push/pop, O(1) peek, O(n) rebuild.
**Real jobs:** "Peek next", "Process next alert", and the alert ordering shown across the GUI.

### 8.6 Max heap (rankings)

A binary max heap over `RankItem {name, score}` with build (Floyd, O(n)), push and pop. It powers
**top alert-generating IPs** (score = alert count from the hash table).

### 8.7 Linked FIFO queue

`QueueNode` singly linked with front/rear pointers and a count: O(1) enqueue and dequeue.
**Real job:** every generated event waits here until `processEventQueue()` indexes it; the queue
size is shown in the dashboard and diagnostics.

### 8.8 Circular queue (analyst ring)

`analystRing[5]` with front/rear indices modulo the capacity. `analystRingNext()` dequeues the
front analyst and immediately re-enqueues them at the rear, so alerts rotate through the five
analysts forever without ever emptying the ring.

### 8.9 Linked stack (investigation history)

`HistoryNode *historyTop` with push/pop/clear. Every accepted alert change is pushed with its
old and new values (status, analyst, resolved time, simulated clock), which is exactly what makes
undo possible.

### 8.10 Doubly linked list (event watch list)

`DNode` stores an event index plus `prev`/`next`, with head/tail/count. Insert at front, back,
after or before a target event, delete by event id in O(1) after lookup, and walk forward or
backward. It is exposed as a console menu ("watch list") and cleared by the reset/load paths.

### 8.11 Sorting algorithms

| Sort | Used for | Complexity |
|---|---|---|
| Merge sort | Events by (time, id) after generation and before indexing | O(n log n) guaranteed, O(n) extra |
| Quick sort | Device event-volume ranking (Lomuto partition, pivot = last) | O(n log n) average, O(n²) worst |
| Insertion sort | Alert indices by the priority predicate | O(n²) worst, fast on nearly sorted data |

### 8.12 Searching algorithms

| Search | Used for |
|---|---|
| Linear | Event by id; device by id/IP |
| Binary | Time-window bounds over the chronologically sorted events |
| Hash | All activity for an IP |
| Trie | IP prefix matches, suspicious indicator matching |

### 8.13 File persistence

Six plain-text files (`devices`, `edges`, `events`, `rules`, `blacklist`, `alerts`) are written by
`saveAll` and validated field-by-field by `loadAll`, which then rebuilds every index and
re-initialises the analyst ring. Reports add `incident_<ip>.txt`, `report_daily_D<day>.txt` and
`report_weekly.txt`.

### 8.14 Complexity summary

| Operation | Structure | Cost |
|---|---|---|
| IP activity lookup | Hash table | O(1) average |
| Time-range events | AVL range | O(log n + k) |
| IP prefix match | Trie | O(L) |
| Most urgent alert | Min-heap | O(log n) |
| Top IP / busiest device | Max heap / quick sort | O(n log n) |
| Queue in/out | Linked FIFO | O(1) |
| Analyst rotation | Circular queue | O(1) |
| Undo | Stack | O(1) |
| Watch-list unlink | Doubly linked list | O(1) after find |
| Event ordering | Merge sort | O(n log n) |

## 9. The codebase, file by file

```
DSA/
├── monitor.h          shared contract: constants, enums, structs, extern globals, prototypes
├── structures.cpp     every hand-written data structure (graph, hash, AVL, queue, tries,
│                      heaps, sorts, searches, analyst ring, history stack, DLL)
├── monitor.cpp        domain logic: seeds, generator, rules, alerts, workflow, investigation,
│                      analytics, reports, persistence
├── main_console.cpp   Phase 1 console front end and the scripted full demonstration
├── vite-app/          Phase 2 web GUI (Vite + React 19 + TypeScript + Tailwind + shadcn/ui)
├── docs/              report, flowcharts, test cases, user manual, guide, code guide
├── README.md          project summary and build instructions
└── .gitignore         build outputs, node_modules, generated text files, test captures
```

| File | Role |
|---|---|
| `monitor.h` | The single shared header. Limits (`MAX_DEVICES 20`, `MAX_EVENTS 1500`, `MAX_ALERTS 300`, `HASH_SIZE 101`, …), enums, the nine core structs, `extern` globals and every prototype. No implementation. |
| `structures.cpp` | Data-structure layer. Owns the global arrays (devices, events, hash table, AVL root, queue, tries, heaps, ring, history, DLL) and their operations. |
| `monitor.cpp` | Application logic. Device seeds, RNG and generator, rule defaults and detection, alert creation and workflow, investigation/analytics queries, report writers, save/load. |
| `main_console.cpp` | The console UI: input validation, formatting helpers, one menu per module, and `runFullDemo()`. |
| `vite-app/src/sim/core.ts` | TypeScript port of `monitor.h` + `structures.cpp` + `monitor.cpp`, with the same constants, seed, structures and results. |
| `vite-app/src/sim/store.ts` | Subscription store and pipeline actions (`generate`, `processQueue`, `detect`, `runFullDemo`, `saveState`, `loadState`). |
| `vite-app/src/pages/*` | One React page per module. |
| `vite-app/src/components/*` | KPI card, bar chart, toast, and the generated shadcn/ui components. |
| `vite-app/src/lib/dryrun/*` | Recorded-step scenarios for the step-by-step visualiser. |
| `docs/*` | Architecture report, flowcharts, test cases with actual results, user manual, and the line-by-line code guide. |

## 10. The console application

### Build and start

```powershell
g++ -std=c++17 -Wall -Wextra structures.cpp monitor.cpp main_console.cpp -o cyber_monitor.exe
.\cyber_monitor.exe
```

On start it prints the banner, loads the default 16-device topology and the default detection
rules/indicators. Every menu reads a numbered choice; `0` always means "back" (or "exit" on the
main menu). Input is validated: a non-number prints `Invalid number, try again.` and re-prompts.

### Main menu

| # | Module | What you can do there |
|---|---|---|
| 1 | Network topology | Show devices/links; add/remove devices and links; simulate device failure or link cut and restore; BFS, DFS, Dijkstra, Prim; connected/disconnected report |
| 2 | Events and indexes | Generate 1,200 events; process the queue; list/summarise; search by id or IP; filter by time window, type, severity; inspect hash chains and AVL; remove a timestamp from the AVL; in-order AVL window; **14 opens the doubly linked watch list** |
| 3 | Suspicious activity detection | Show rules and indicators; add/remove indicators; configure a rule; set the duplicate interval; run detection; restore defaults |
| 4 | Alert management | Summary; peek/process the priority queue; list alerts (by id or by severity); update status; undo; show the history stack; escalation report |
| 5 | Network investigation | IP activity (hash); prefix search (trie); neighbours; path trace; suspicious timeline (AVL); device volumes (quick sort); incident report |
| 6 | Security analytics | Top alert IPs (max heap); severity/rule counts; device volumes; hourly activity; average resolution; alerts sorted by severity; daily/weekly reports |
| 7 | System | Save all state; load it back; reload default topology; restore detection defaults |
| 8 | Full demonstration | The 8-step scripted tour described below |
| 0 | Exit | Frees every global structure and prints "Goodbye." |

### The scripted demonstration (option 8)

1. Fresh network, 1,200 events, queue processing (prints hash/AVL/trie statistics).
2. Shortest path before any failure.
3. Cut a link, show the alternative path, restore it.
4. Run detection and show the top priority alert.
5. Process three alerts in priority order, resolve one, mark one false positive.
6. Investigate `203.0.113.66` and run a trie prefix search.
7. Suspicious timeline from the AVL tree.
8. Analytics, incident report, weekly report and state save.

It can be piped non-interactively, which is handy for verification:

```powershell
"8`n0`n" | .\cyber_monitor.exe
```

## 11. The web application

### Stack and architecture

| Layer | Choice |
|---|---|
| Build | Vite 8 |
| UI | React 19 + TypeScript |
| Styling | Tailwind CSS 4 + shadcn/ui (Base UI primitives) |
| Simulation | `src/sim/core.ts` (TypeScript port of the C++ core) |
| State | `src/sim/store.ts` (version counter + `useSyncExternalStore`) |

The web app does not link the C++ core. `core.ts` mirrors it exactly: same constants, same LCG,
same generator, same hand-written structures, same rules and the same default result (1,200
events, 34 alerts, 201 suppressed). Every mutating action goes through the store's `act()` so the
open page re-renders.

### Running it

```powershell
cd vite-app
npm install
npm run dev        # http://localhost:5173
```

or, for the production bundle, `npm run build` then `npm run preview`.

### The interface

The window is a fixed sidebar plus a content area:

- **Sidebar:** the Sentinel Grid brand, nine numbered navigation entries (01–09), the
  "Run full demo" button and a footer reminding you that all data is simulated (seed
  `20261223u`).
- **Top bar:** the page title and description, the theme controls (**Blue / Green** accent
  switcher and a light/dark toggle), the live clock (`sim N min · M open in PQ`), and the three
  global pipeline buttons: **Generate 1,200**, **Process queue** and **Run detection**.
- **Toast:** short feedback messages appear at the bottom centre after actions.
- The app preloads the demo pipeline on first load, so every page has data immediately.

#### 01 Dashboard

*What you see:* four KPI cards (events indexed, open alerts in queue, high-risk alerts, average
resolution), the 24-hour activity chart, the alert severity mix, the seven most urgent High/
Critical alerts, and an operational-state panel (devices online, active links, queue, hash, AVL,
trie, suppressed duplicates).
*What you can do:* the quick buttons Generate 1,200 / Process Queue / Run Detection drive the
pipeline; "Open Alerts →" jumps to page 05.

#### 02 Topology

*What you see:* a painted map of the simulated network with device cards coloured by type
(router, switch, workstation, server; grey/dashed when offline) and weighted links (dashed red
when cut). The right side has the algorithm runner and tabs for the device and link tables.
*What you can do:* click a device to select it; **+ Device** / **− Device** add or remove;
**+ Link** connects two devices with a latency; **Fail / Restore Device** flips the selected
device; **Restore topology** reloads the default 16-device network; in the Links tab each link
can be cut/restored or removed. Choose BFS, DFS, Dijkstra (with destination), Prim or Connected
components and press **Run algorithm** to highlight the visited nodes/edges and print the result
(hops, distances, path, MST edges or connectivity report). **Clear highlight** removes the glow.

#### 03 Events

*What you see:* the event table (time, id, type, severity, both IPs, service, both devices), a
detail line for the selected row, and an index-health panel with the hash bucket/chains dump.
*What you can do:* **Search IP (hash)** lists every event where the IP is source or
destination, oldest first; **Find ID (linear)** jumps to one event; quick filters narrow by type,
severity and day; **Show all events** resets; the AVL button removes the selected id from the
time index only (the event array is untouched). At most 400 rows are shown at a time for speed.

#### 04 Detection

*What you see:* four KPI cards, the six editable rules, the last-run severity chart and per-rule
counts, the suspicious-indicator trie editor, the duplicate interval and a rule cheat sheet.
*What you can do:* toggle a rule, edit its threshold/window, press **Apply rule changes**;
**Restore defaults** reinitialises everything; add or remove indicators (prefixes allowed);
change the suppression interval; **Run detection now** evaluates the rules.

#### 05 Alerts

*What you see:* the priority-queue summary, the alert table (filters + "Priority order" toggle),
a detail card for the selected alert, the status buttons, the escalation watch and the
investigation history stack.
*What you can do:* **Peek Next** shows the most urgent alert without consuming it; **Process Next
Alert** assigns the next analyst and marks it Investigating; **Undo Last** reverses the last
change (including the simulated clock). Select any alert and set it to Investigating, Resolved,
False Positive or Open. **View escalation notifications** opens the unresolved High/Critical
report.

#### 06 Investigation

Four tabs:

- **IP Activity:** hash lookup for an IP, its chronological events and linked alerts, with a
  suspicious/trie verdict.
- **Trie & Paths:** prefix search over observed IPs (with per-IP event/alert counts), the
  adjacency neighbour view, and a Dijkstra path trace between any two devices.
- **Suspicious Timeline:** AVL in-order list of indicator-matched or restricted-service events.
- **Reports & Rankings:** quick-sorted device volumes with shares, and an incident report
  generator that previews and downloads `incident_<ip>.txt`.

#### 07 Analytics

KPI cards, hourly activity, events per simulated day, alerts by rule, top alert-generating IPs
(max heap) and device event volume (quick sort), plus **Write daily report** (choose a day) and
**Write weekly report**, which download the plain-text reports.

#### 08 Dry run

A learning tool: a library of ten modules (hash table, min-heap/priority queue, FIFO + circular
queue, stack, graph BFS, AVL tree, trie, merge sort, quick sort, insertion sort). Selecting one
shows a step-by-step visualisation with **Step**, **Step back**, **Auto run**, **Reset** and
**End**, a 0.5×/1×/2× speed control, a "How it works" note and a clickable step log. The hash
table, for example, shows each bucket and the chaining as keys are inserted.

#### 09 System

*What you see:* the state banner, the six persistence files with their in-memory sizes, the
session action log, runtime diagnostics and simulation options.
*What you can do:* **Save state** downloads `sentinel-grid-state.json` (the six text files in one
bundle) and each file can be downloaded individually; **Load state** reads that bundle back;
**Reset all state** restores defaults; **Rebuild all indexes from the event array** recreates the
queue/hash/AVL/trie; **Restore default 16-device topology only** keeps events and rules.

## 12. Building and running

### Console (C++17)

```powershell
g++ -std=c++17 -Wall -Wextra structures.cpp monitor.cpp main_console.cpp -o cyber_monitor.exe
.\cyber_monitor.exe
```

The build is clean with `-Wall -Wextra`. Run from any directory: save files and reports are
written to the current working directory.

### Web (Node.js + npm)

```powershell
cd vite-app
npm install
npm run dev        # development server
npm run build      # production bundle in dist/
npm run preview    # serve the built bundle
npm run typecheck  # TypeScript check
```

The web app keeps its state in memory; persistence is through the JSON bundle download/upload on
the System page.

## 13. Testing and verified results

- **Determinism:** two runs with the same seed produce identical events, alerts and rankings.
- **Full demo (console):** 34 alerts created, 201 duplicates suppressed, severity Low 2 /
  Medium 3 / High 28 / Critical 1, top alert #14 Critical R3 from `198.51.100.23`; the final
  weekly report and save both succeed.
- **Web parity:** the same numbers appear on the Dashboard/Detection pages, and the workflow was
  verified in a real browser (process → resolve → undo restores the clock from 15 to 0).
- **Index health after processing:** 22 IP entries in 19 of 101 buckets; AVL 1,068 nodes, height
  10; observed-IP trie 22 keys / 75 nodes; suspicious trie 3 keys / 32 nodes.
- **GUI checks:** `npm run typecheck` and `npm run build` pass; every page was screenshotted and
  produced zero console errors.
- `docs/TEST_CASES.md` contains the full test plan with the observed results for the console.

## 14. Limitations and future work

**Limitations**

- All data is simulated; no real network traffic is inspected. This is a feature for safety and
  reproducibility, not a real IDS.
- Fixed capacities (`MAX_DEVICES 20`, `MAX_EVENTS 1500`, `MAX_ALERTS 300`) bound the arrays.
- Single-threaded, single-user simulation with a simplified time model (minutes as integers).
- The web app's persistence is download/upload rather than automatic local storage.
- The C++ core avoids STL containers by requirement, so some operations are O(n) where the STL
  would do better.

**Future work**

- More detection rules and an editable rule DSL.
- Streaming ingestion of synthetic events over time instead of a fixed 1,200-event batch.
- Saving/restoring the web state in `localStorage` as well as files.
- Exporting the analytics as real PDF/CSV reports.
- Unit-test harnesses around the core functions.

