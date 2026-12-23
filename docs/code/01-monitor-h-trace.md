> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

# Chapter 01 — The Shared Contract and the Trace Hook

This chapter covers the three smallest but most important files: `monitor.h`, the single header
that every core file includes, and `trace.h`/`trace.cpp`, the tracing hook that the GUI Displays
page plugs into. Line numbers are 1-based and match the committed files.

The header is the "contract" of the project: it declares the fixed limits, the enums and structs
that model the domain, the global arrays that hold all state, and every function that
`structures.cpp` and `monitor.cpp` implement. Because the console and the GUI both include this
same header, they always see exactly the same data model.

## `monitor.h` — shared constants, structs, globals and prototypes (332 lines)

`monitor.h` is included by every core translation unit and by the GUI pages through
`UiCommon.h`. It deliberately contains no implementation, only declarations, so it can be
included many times without cost.

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef MONITOR_H` … `#define MONITOR_H` | Classic include guard: the first inclusion defines the macro, later inclusions skip the whole file, preventing duplicate struct/enum definitions in one translation unit. |
| 3–5 | `#include <string>` … `using namespace std;` | The header only needs `std::string`. `using namespace std;` is the course/assignment style; the core files are restricted to `<iostream>`, `<string>` and `<fstream>` only. |
| 6–14 | `const int MAX_DEVICES = 20;` … `const int MINUTES_PER_WEEK = 7 * MINUTES_PER_DAY;` | Project-wide limits. `MAX_DEVICES` sizes every topology array (the seeded network has 16, leaving room to add 4); `MAX_EVENTS` (1500) is larger than the required 1,200 so extra events can be generated; `MAX_ALERTS` caps the alert array; `HASH_SIZE = 101` is a prime, which spreads IP keys evenly across separate-chaining buckets; `MAX_ANALYSTS` is the circular analyst ring capacity; `MINUTES_PER_DAY` is 24 × 60 and `MINUTES_PER_WEEK` is the 7-day simulation window. Time is stored as an integer count of minutes since Day 1 00:00. |
| 15–24 | `enum EventType {` … `EVENT_TYPE_COUNT = 5` | The five event types the generator produces: failed login, successful login, connection, service access and file access. `EVENT_TYPE_COUNT` lets loops iterate all types and sizes filter arrays without hard-coding 5. |
| 25–31 | `enum Severity {` … `SEV_CRITICAL = 4` | Severity levels 1–4, higher meaning worse. Rules assign these, the priority queue compares them and the GUI colours them (Low green → Critical rose). |
| 32–42 | `struct Event {` … `Event() : id(0), time(0), type(0), severity(0) {}` | One simulated security event. `time` is minutes since Day 1 00:00, `type` is an `EventType`, `service` is `"http"`, `"ssh"`, `"sql"`, … or empty, `severity` is a `Severity`. The small constructor zeroes the scalars; `string` members construct themselves. No pointers, so an event is a plain value stored in the global array. |
| 43–45 | `extern Event events[MAX_EVENTS];` … `extern int eventCount;` | The event store is a fixed array plus a counter (the assignment's required style). `extern` says "defined in exactly one .cpp", here `monitor.cpp`, while everybody else only sees the declaration. |
| 46–49 | `int deviceSeedCount();` … `void getDeviceSeed(int i, string &id, string &ip, int &type);` | Accessors for the built-in device templates. Both the topology initialiser and the event generator use them, so events always refer to devices that actually exist with consistent IPs. Output parameters are references because the core avoids tuples/STL. |
| 50–57 | `enum DeviceType {` … `DEV_SERVER = 3` | Device kinds; used for colours, labels and the GUI map icons. |
| 58–68 | `struct AdjNode;` … `Device() : type(0), online(true), head(NULL) {}` | `Device` is one vertex: id, IP, type, an `online` flag (simulated failure) and `head`, the start of its adjacency list. The forward declaration of `AdjNode` is enough because only a pointer is stored. |
| 69–76 | `struct AdjNode {` … `AdjNode() : to(0), latency(0), active(true), next(NULL) {}` | One edge as seen from one endpoint: `to` is an index into `devices[]`, `latency` is the simulated link cost in ms, `active` models a cut cable, `next` chains the rest of the neighbours. This is the adjacency-list representation. |
| 77–79 | `extern Device devices[MAX_DEVICES];` … `extern int deviceCount;` | The global graph storage, again fixed array + counter. |
| 80–81 | `int initTopology();` … `void clearGraph();` | `initTopology` builds the seeded 16-device network and returns the device count; `clearGraph` walks every adjacency list and frees it (used before rebuilding). |
| 82–93 | `const char *deviceTypeName(int type);` … `int onlineDeviceCount();` | Topology API. `findDevice`/`findDeviceByIp` are linear searches (only 20 devices). `addDevice`/`addLink` validate capacity, duplicates and unknown ids; `removeDevice` also unlinks every edge that pointed at it; `setLinkActive` and `setDeviceOnline` simulate failures; `onlineDeviceCount` feeds the "16 / 16 devices online" diagnostics. |
| 94–100 | `// Traversals. Arrays are sized MAX_DEVICES and filled by the functions.` … `string buildPath(int src, int dst, const int parent[]);` | All traversals write into caller-provided arrays of `MAX_DEVICES` and return a count. BFS fills hop distances, parents and visit order; DFS fills order and parent; Dijkstra fills shortest distance (`-1` = unreachable), parent and pop order; Prim fills the chosen MST edges (`mstU/mstV/mstW`) and returns how many. `buildPath` walks the parent array backwards to render a path string like `ws-01 -> edge-switch-1 -> ...`. |
| 101–108 | `int generateEvents(int count);` … `const char *severityName(int severity);` | Event lifecycle. `generateEvents` resets indexes and fills `events[]`; `enqueueAllEvents` pushes every event into the FIFO queue; `processEventQueue` drains it into the hash table, AVL tree and observed-IP trie and returns how many were processed. The two name helpers map enums to printable text for console and GUI. |
| 109–115 | `struct EventPtr {` … `EventPtr(int idx = 0) : eventIndex(idx), next(NULL) {}` | Minimal singly linked list node holding an event index. It is reused by hash entries (all events of an IP) and AVL nodes (all events of a timestamp), which is why it lives in the shared header rather than inside either structure. |
| 116–127 | `struct HashEntry {` … `HashEntry() : events(NULL), alertCount(0), next(NULL) {}` | One separate-chaining bucket entry: the IP key, its event list, how many alerts reference this IP, and the chain pointer. `hashTable[HASH_SIZE]` plus `hashEntryCount` are the whole table. |
| 128–138 | `int hashIpIndex(const string &ip);` … `void hashClearAlertCounts();` | Hash operations: compute a bucket, clear, insert an event index, find an entry, count an IP's events, remove an IP, increment its alert count, and diagnostics (`hashMaxChainLength`, `hashUsedBuckets`) shown in the GUI. `hashClearAlertCounts` is used when alerts are rebuilt so counts do not double. |
| 139–152 | `// One node per distinct timestamp.` … `explicit TimeNode(int t) : time(t), height(0), events(NULL), left(NULL), right(NULL) {}` | The AVL node is keyed by a distinct timestamp; all events sharing that minute hang off `events` as an `EventPtr` list, so duplicate timestamps never become duplicate tree keys. `height` is cached for balancing. `avlRoot`/`avlNodes` are the tree's globals. |
| 153–161 | `int avlHeight(TimeNode *n);` … `int avlNodeCount();` | AVL API: height/balance helpers, clear, insert (time, event), remove one event from one timestamp (deleting the node when its list empties), find a timestamp, in-order range collection between two times returning the number of events, and a node count. |
| 162–168 | `struct QueueNode {` … `explicit QueueNode(int idx) : eventIndex(idx), next(NULL) {}` | Linked FIFO node holding an event index. `queueFront`, `queueRear` and `queueCount` implement the queue with O(1) enqueue and dequeue. |
| 169–177 | `void queueClear();` … `int queueSize();` | Queue operations; `dequeueEvent` returns `-1` when empty so callers can loop `while (idx != -1)`. |
| 178–184 | `void mergeSortEvents();` … `int linearSearchEventById(int id);` | Sorting and searching over `events[]`. `mergeSortEvents` orders by time then id (stable, deterministic). Lower/upper bound are binary searches over that sorted array for time-window queries. `linearSearchEventById` scans for an id, returning its index or `-1`. |
| 185–194 | `const int TRIE_ALPHA = 12;` … `TrieNode() : isEnd(false) {` | Alphabet size 12 covers `0-9`, `.` and `:`. `TrieNode` has a fixed child array (no maps) and an `isEnd` flag. The constructor nulls every child. |
| 195–206 | `extern TrieNode *ipTrie;` … `int trieKeyCount(TrieNode *root);` | Two tries: `ipTrie` stores every observed IP; `suspiciousTrie` stores indicators which may be prefixes (e.g. `198.51.100.`). The API clears, inserts, tests "stored key is a prefix of this string", collects all keys under a prefix, removes with pruning, and counts nodes/keys. |
| 207–217 | `const int RULE_COUNT = 6;` … `enum AlertStatus {` … `ALERT_FALSE_POSITIVE = 3` | Detection limits and the alert lifecycle: Open → Investigating → Resolved or False Positive. Status values are array indices in reports and counts. |
| 218–227 | `struct Rule {` … `Rule() : id(0), threshold(0), window(0), severity(1), enabled(true) {}` | A detection rule: name/description for display, `threshold` and `window` (0 threshold = single-event trigger), severity and an enable flag. Rules are editable in the console and the GUI. |
| 228–241 | `struct Alert {` … `Alert() : id(0), ... resolvedTime(-1) {}` | An alert references the triggering event (`eventId`/`eventIndex`), the source IP, the rule, severity and event time; it tracks workflow state (`status`, assigned `analyst`) and the simulated clock values `raisedTime`/`resolvedTime` used for resolution metrics. |
| 242–251 | `extern Rule rules[RULE_COUNT];` … `extern int simNow;` | All detection state: the six rules, the duplicate-suppression interval, the indicator list mirrored from the trie, the analyst names, the alerts, the suppressed counter and the simulated analyst clock. |
| 252–262 | `void initDetection();` … `int alertIndexById(int id);` | Detection API. `initDetection` resets rules, interval, indicators, analyst ring and alerts to defaults. `isSuspiciousSource` matches an IP against the indicator trie; `isRestrictedService` flags telnet/rdp/sql. `runDetection` evaluates all rules and rebuilds the alert queue. `alertIndexById` maps a stable alert id to its array slot. |
| 263–270 | `// priority queue over alerts` … `void rebuildAlertHeap();` | The min-heap over alert indices where "min" means "most urgent first": severity descending, event time ascending, alert id ascending. Push/pop/peek/size plus a rebuild after bulk changes. |
| 271–274 | `int processNextAlert();` … `bool undoLastAlertAction();` | Workflow actions: pop the top alert, assign an analyst and mark it Investigating; update any alert's status; undo the last status change by popping the history stack. |
| 275–282 | `struct RankItem {` … `RankItem(const string &n, int s) : name(n), score(s) {}` | Generic `(name, score)` pair used by both ranking features (top alert IPs, busiest devices). Two constructors keep call sites short. |
| 283–288 | `void maxHeapBuildRank(...)` … `void insertionSortAlertIndices(int idx[], int n);` | Ranking primitives: build/push/pop a max heap, quick sort (`score` desc, name asc for determinism) and insertion sort of alert indices by the priority order. |
| 289–292 | `void analystRingInit();` … `int analystRingSize();` | The circular queue of analysts: initialise, take the next index round-robin (`-1` if empty), and query its size. |
| 293–303 | `struct HistoryNode {` … `HistoryNode() : ... next(NULL) {}` | One undoable action on the history stack: a description, the alert and its old/new status/analyst/resolved time, the simulated time, and the stack link. |
| 304–311 | `extern HistoryNode *historyTop;` … `void historyClear();` | Stack state and operations. `historyPush` records one change; `historyPop` returns the top node through a reference; `historyClear` frees everything. |
| 312–322 | `int collectEventsForIp(...)` … `int sortedAlertsBySeverity(int out[]);` | Investigation/analytics API: chronological events for an IP (hash), suspicious timeline (AVL), top alert IPs (max heap), device volumes (quick sort), severity/rule/hourly counts, average resolution time (`-1` if none) and alerts sorted by severity (insertion sort). |
| 323–329 | `bool writeIncidentReport(...)` … `bool loadAll(string &message);` | Reports and persistence. Each writer returns false on I/O failure and fills `fileName` with the file it wrote. `saveAll`/`loadAll` persist the six state files and fill a human-readable `message` for the console/GUI. |
| 330–331 | `void rebuildIndexesFromEvents();` | Rebuilds queue/hash/AVL/trie from the in-memory `events[]` array after a load or manual event edits. |
| 332 | `#endif` | Ends the include guard. |

### Notes for `monitor.h`

- Every collection is a fixed array plus a counter (`events`, `devices`, `alerts`, hash buckets);
  capacity limits are checked by the mutating functions, never by the arrays themselves.
- Time is always an `int` number of minutes since Day 1 00:00; formatting to `D# HH:MM` is a
  presentation concern done by `Ui::formatTime` in the GUI and by the console formatter.
- `extern` globals are defined exactly once, in `monitor.cpp`, which is why linking both front
  ends against the same core is safe.
- `EventPtr` is shared by the hash table and the AVL tree; `RankItem` is shared by both ranking
  features.
- The header is part of the restricted core: no STL containers, no classes, no templates.

## `trace.h` — tracing contract for the Displays page (37 lines)

The trace hook is how the GUI observes the core without the core knowing about Qt. A sink is a
plain function pointer, so `trace.cpp` stays dependency-free.

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#ifndef TRACE_H` … `#define TRACE_H` | Include guard. |
| 3–5 | `#include <string>` … `using namespace std;` | Only `std::string` is needed. |
| 6–7 | `// One step of a data-structure operation...` | Documents the purpose: one record per meaningful algorithm step, replayed by the GUI. |
| 8–16 | `struct TraceRecord {` … `TraceRecord() : index(0), value(0) {}` | A self-contained value record: which structure and operation it belongs to, an action word (`begin`, `visit`, `compare`, `swap`, `rotate`, `end`, …), a human-readable label, and two integers whose meaning depends on the structure (position, distance, priority, balance factor…). The defaults make partial records safe. |
| 17–18 | `typedef void (*TraceSink)(const TraceRecord &);` | The sink type: an ordinary C function pointer taking a record by const reference. The GUI passes a static function that forwards to `TraceCollector`; the console passes nothing. |
| 19–21 | `// Installs the collector. NULL disables tracing.` … `void setTraceSink(TraceSink sink);` | Installs/replaces the sink. `NULL` turns tracing off again. |
| 22–24 | `// Console debugging...` … `void setTraceVerbose(bool on);` | Separately from a sink, the console can print every trace line to `cout` for debugging. |
| 25–29 | `// Main hook used by the structures...` … `int index = 0, int value = 0);` | The function every structure calls. Default arguments keep call sites short (`trace("hash", "lookup", "probe", ip)`), and the implementation returns immediately when no sink and no verbose flag are active, so the cost in the console build is one branch. |
| 30–33 | `// Marks the start and end...` … `void traceEnd();` | `traceBegin`/`traceEnd` delimit one replayable operation. The collector groups records between them into a `TraceSession`, which is exactly what the Displays page lists. |
| 34–36 | `bool traceActive();` | Lets a caller skip building expensive labels when nobody is listening. |
| 37 | `#endif` | Ends the include guard. |

### Notes for `trace.h`

- The core never includes any GUI header; the dependency arrow points from GUI to core, not back.
- `TraceSink` is a function pointer, not `std::function`, keeping the core header STL-free.
- Records are copied into the sink, so the collector owns its data independently of the caller.

## `trace.cpp` — the trace implementation (43 lines)

| Lines | Code | Explanation |
|---|---|---|
| 1–4 | `#include "trace.h"` … `using namespace std;` | The implementation needs the header and `cout`. |
| 5–7 | `static TraceSink sink = NULL;` … `static bool verbose = false;` | File-scope state: the installed sink (initially none) and the verbose flag. `static` gives internal linkage, so no other file can touch them except through the setters. |
| 8–11 | `void setTraceSink(TraceSink s) {` … `}` | Stores the sink. The GUI calls this once at startup with its collector trampoline; passing `NULL` detaches it. |
| 12–15 | `void setTraceVerbose(bool on) {` … `}` | Stores the console debug flag. |
| 16–19 | `bool traceActive() {` … `}` | True when anything is listening (sink installed or verbose printing). |
| 20–23 | `void trace(const string &structure, ...` … `if (!sink && !verbose) return;` | The hot path. When tracing is off this is a single comparison and return, which is why the core can call it liberally without slowing the normal build. |
| 24–30 | `TraceRecord r;` … `r.value = value;` | Copies the arguments into a record by value; the caller's strings are not referenced afterwards. |
| 31–32 | `if (sink) sink(r);` | Delivers the record to the collector first (GUI). |
| 33–34 | `if (verbose)` … `cout << ...` | Optionally also prints a compact human-readable line to the console for debugging. |
| 35 | `}` | Ends `trace`. |
| 36–39 | `void traceBegin(const string &structure, const string &operation) {` … `}` | Shortcut for `trace(structure, operation, "begin", "", 0, 0)`; the collector uses the `begin` action to open a new session. |
| 40–43 | `void traceEnd() {` … `}` | Emits the matching `end` action with empty structure/operation; the collector closes the open session. |

### Notes for `trace.cpp`

- Both delivery mechanisms are independent: a sink can be installed while verbose output is off,
  which is the normal GUI configuration.
- The file has no Qt dependency at all; the Qt-aware collector lives in `gui/src/TraceCollector.cpp`.
- Because the sink is a raw function pointer, it must outlive its use (the collector is a
  singleton for exactly that reason).
