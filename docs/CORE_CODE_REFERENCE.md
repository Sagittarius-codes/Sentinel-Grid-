# Sentinel Grid Core — Complete Function Reference

**Every function of the C++ core, explained: what it does, how, and why.**

This document covers the four core translation units that make up the C++ implementation:

| File | Lines | Role |
|---|---|---|
| `monitor.h` | 357 | The shared contract: constants, enums, structs, global state, prototypes |
| `structures.cpp` | 1210 | All hand-written data structures and their algorithms |
| `monitor.cpp` | 993 | Domain logic: seeds, generator, detection, workflow, analytics, reports, persistence |
| `main_console.cpp` | 1424 | The console front end: menus, validation, formatting, full demo |

Entries are grouped by module and follow the order of the source files. Each entry gives the
signature, then explains **what** it does, **how** it does it, and **why** it exists (including
complexity and edge cases where they matter). The web GUI mirrors this design in
`vite-app/src/sim/core.ts`.

---

## 1. `monitor.h` — the shared contract

The header only *declares*: every global is defined once in a `.cpp` (mostly `monitor.cpp` or
`structures.cpp`), and every function is implemented in one of them. Including it gives every
translation unit the same data model.

### 1.1 Limits and constants

| Declaration | Why it exists |
|---|---|
| `MAX_DEVICES = 20` | Capacity of the fixed device array. The seeded network uses 16, leaving room for 4 user-added devices. Every topology array is sized with it. |
| `MAX_EVENTS = 1500` | Event capacity. Larger than the required 1,200 so extra events can be generated; also the size of every index output array. |
| `MAX_ALERTS = 300` | Alert capacity and the size of the alert-index heap. |
| `HASH_SIZE = 101` | Bucket count of the chaining hash table. Prime, so the DJB2 hash spreads similar IP strings evenly. |
| `MAX_ANALYSTS = 5` | Capacity of the circular analyst ring. |
| `MINUTES_PER_DAY = 1440` | 24 × 60; converts minute counts to days and hours. |
| `MINUTES_PER_WEEK = 7 * MINUTES_PER_DAY` | The 10,080-minute simulated window; upper bound for every time value. |
| `TRIE_ALPHA = 12` | Children per trie node: `0`–`9`, `.` and `:`. |

### 1.2 Enumerations

- `EventType` (`EV_LOGIN_FAIL` … `EV_FILE_ACCESS`, plus `EVENT_TYPE_COUNT`) labels each event. The
  count member lets loops iterate all types without hard-coding 5.
- `Severity` (`SEV_LOW = 1` … `SEV_CRITICAL = 4`) is ordered: higher is worse, which is exactly what
  the priority queue compares.
- `DeviceType` (`DEV_ROUTER` … `DEV_SERVER`) drives colours, labels and the topology layout.
- `AlertStatus` (`ALERT_OPEN`, `ALERT_INVESTIGATING`, `ALERT_RESOLVED`, `ALERT_FALSE_POSITIVE`) is
  the workflow state machine's alphabet.

### 1.3 Structs

| Struct | Fields and meaning |
|---|---|
| `Event` | `id`, source/destination IP and device, `time` (minutes since Day 1 00:00), `type`, `service`, `severity`. The small constructor zeroes the scalars. |
| `Device` | One graph vertex: `id`, `ip`, `type`, `online`, and `head` of its adjacency list. |
| `AdjNode` | One directed half-edge: `to` (device index), `latency`, `active`, `next`. Undirected links are two of these. |
| `EventPtr` | Singly linked event-index node shared by hash buckets and AVL timestamp nodes. |
| `HashEntry` | One chained bucket entry: IP `key`, `events` list, `alertCount`, `next`. |
| `TimeNode` | One AVL node per distinct timestamp: `time`, cached `height`, `events` list, `left`, `right`. |
| `QueueNode` | FIFO node holding an event index. |
| `TrieNode` | Fixed 12-slot child array plus an `isEnd` marker. |
| `Rule` | `id`, `name`, `description`, `threshold`, `window`, `severity`, `enabled`. |
| `Alert` | `id`, event link (`eventId`, `eventIndex`), `srcIp`, `ruleId`, `severity`, `time`, `status`, `analyst`, `raisedTime`, `resolvedTime`. |
| `RankItem` | Generic `(name, score)` pair for rankings (top IPs, device volumes). |
| `HistoryNode` | Undo record: action text, alert id, old/new status, analyst, resolved time, simulated clock, and the stack link. |
| `DNode` | Doubly linked watch-list node: event index plus `prev`/`next`. |

### 1.4 Global state (declared `extern` here, defined in a .cpp)

`events[]`/`eventCount`, `devices[]`/`deviceCount`, `hashTable[]`/`hashEntryCount`,
`avlRoot`/`avlNodes`, `queueFront`/`queueRear`/`queueCount`, `ipTrie`, `suspiciousTrie`,
`rules[]`, `duplicateInterval`, `suspiciousList[]`/`suspiciousCount`, `analysts[]`,
`alerts[]`/`alertCount`, `suppressedAlertCount`, `simNow`, `historyTop`/`historyCount`, and the
DLL's `dllHead`/`dllTail`/`dllCount`.

Why globals: the project follows the fixed-array-with-counter style required by the assignment,
and both front ends (console and web port) share one simulation instance. The `extern`/definition
split is what lets several `.cpp` files see the same state without duplicating it.

### 1.5 Function groups

| Group | Declarations | Contract |
|---|---|---|
| Device seeds | `deviceSeedCount`, `getDeviceSeed` | Read-only access to the 16 built-in templates shared by topology and generator. |
| Graph | `initTopology`, `clearGraph`, `deviceTypeName`, `findDevice`, `findDeviceByIp`, `addDevice`, `removeDevice`, `addLink`, `addLinkByIndex`, `removeLink`, `setLinkActive`, `setDeviceOnline`, `onlineDeviceCount` | Mutation validates and returns `-1`/`false` on failure; queries never mutate. |
| Traversals | `graphBfs`, `graphDfs`, `graphDijkstra`, `graphPrim`, `buildPath` | Caller supplies `MAX_DEVICES`-sized arrays; each returns a count (or the path string). |
| Events | `generateEvents`, `resetEvents`, `enqueueAllEvents`, `processEventQueue`, `eventTypeName`, `severityName` | Generation resets derived state; names map enums to text. |
| Hash | `hashIpIndex`, `hashClear`, `hashInsertEvent`, `hashFind`, `hashEventCount`, `hashRemoveIp`, `hashAddAlert`, `hashMaxChainLength`, `hashUsedBuckets`, `hashClearAlertCounts` | IP-keyed operations over the chained table. |
| AVL | `avlHeight`, `avlBalance`, `avlClear`, `avlInsert`, `avlRemove`, `avlFindTime`, `avlRange`, `avlNodeCount` | Timestamp-keyed tree; range query returns event indices in order. |
| Queue | `queueClear`, `enqueueEvent`, `dequeueEvent`, `queueSize` | FIFO of event indices; `dequeueEvent` returns `-1` when empty. |
| Sorts/searches | `mergeSortEvents`, `lowerBoundTime`, `upperBoundTime`, `linearSearchEventById` | Operate on the global event array. |
| Tries | `trieClear`, `trieInsert`, `trieContainsPrefix`, `triePrefixSearch`, `trieRemove`, `trieNodeCount`, `trieKeyCount` | Root passed by reference for mutators, by value for queries. |
| Detection | `initDetection`, `resetRules`, `resetAlertSystem`, `isSuspiciousSource`, `isRestrictedService`, `addSuspiciousIndicator`, `removeSuspiciousIndicator`, `runDetection`, `alertStatusName`, `alertIndexById` | Rule state and the detection pass. |
| Alert PQ | `alertHeapClear`, `alertHeapPush`, `alertHeapPop`, `alertHeapPeek`, `alertHeapSize`, `rebuildAlertHeap` | Min-heap over alert indices in priority order. |
| Workflow | `processNextAlert`, `updateAlertStatus`, `undoLastAlertAction` | State transitions that also maintain the heap and history. |
| Rankings/sorts | `maxHeapBuildRank`, `maxHeapPushRank`, `maxHeapPopRank`, `quickSortRanks`, `insertionSortAlertIndices` | Generic `RankItem` heap and sorts; alert indices by priority. |
| Analyst ring | `analystRingInit`, `analystRingNext`, `analystRingSize` | Circular round-robin assignment. |
| History | `historyPush`, `historyPop`, `historyClear` | Stack of undo records. |
| DLL | `dllClear`, insert front/back/after/before, `dllDeleteByEventId`, `dllFindByEventId`, `dllForward`, `dllBackward` | Watch list of events with O(1) unlinking once found. |
| Investigation/analytics | `collectEventsForIp`, `collectSuspiciousTimeline`, `topAlertIps`, `rankDeviceVolumes`, `alertSeverityCounts`, `alertRuleCounts`, `hourlyActivity`, `averageResolutionMinutes`, `sortedAlertsBySeverity` | Read-only aggregations used by the console and the GUI. |
| Reports/persistence | `writeIncidentReport`, `writeDailyReport`, `writeWeeklyReport`, `saveAll`, `loadAll`, `rebuildIndexesFromEvents` | Writers return false with a filled `fileName`/`message` on failure; loaders validate before trusting. |

## 2. `structures.cpp` — the data structures

This file owns the C++ implementation of every required structure. Functions are grouped exactly
as the file is: graph, hash, AVL, queue, sorts/searches, tries, alert heap, rank heap, sorts,
analyst ring, history stack, doubly linked list, and the default topology.

### 2.1 Network topology graph (adjacency list)

**`const char *deviceTypeName(int type)`** — Maps a device type to `"Router"`, `"Switch"`,
`"Workstation"` or `"Server"`; returns `"Unknown"` for anything else so display code never crashes.

**`void clearGraph()`** — Frees every `AdjNode` of every device (walking each list and saving
`next` before `delete`), resets each device slot with a fresh `Device()`, and zeroes
`deviceCount`. It is the leak-free reset used before rebuilding the topology.

**`int findDevice(const string &id)`** / **`int findDeviceByIp(const string &ip)`** — Linear
searches over the at-most-20 devices, returning the index or `-1`. Linear is correct here because
the table is tiny and ids are not sorted.

**`static bool hasBlankChar(const string &s)`** — True if the string contains a space, tab or
newline. The save format is whitespace-separated, so ids/IPs with blanks would corrupt it; the
add-device validation rejects them.

**`int addDevice(const string &id, const string &ip, int type)`** — Validates non-empty and
blank-free fields, a valid type, unique id and IP, and capacity; then appends a new online device
and returns its index (or `-1`). Every rejection leaves the graph untouched so the caller can
print one generic failure.

**`static int removeAdjNodes(int from, int to)`** — Unlinks and deletes every edge from `from`
pointing at `to` using a `prev` pointer, returning how many were removed. Used twice by
`removeLink` (both directions) and for each other device by `removeDevice`.

**`bool removeDevice(const string &id)`** — Resolves the index, frees its own list, removes all
edges pointing at it, **renumbers** every neighbour index greater than it (`n->to--`, because the
array compacts), shifts the device slots left, clears the last slot and decrements the count.
Renumbering is essential: adjacency nodes store positions, not pointers.

**`bool addLinkByIndex(int a, int b, int latency)`** — Validates indices, rejects self-links,
non-positive latency and duplicates (scanning one list is enough), then allocates one `AdjNode` in
each endpoint's list by head insertion (O(1) each). Undirected links are therefore stored twice.

**`bool addLink(const string &a, const string &b, int latency)`** — Name-based wrapper that
resolves both ids and delegates; `false` if either is unknown.

**`bool removeLink(const string &a, const string &b)`** — Removes both half-edges and reports
whether at least one existed.

**`bool setLinkActive(const string &a, const string &b, bool up)`** — Flips the `active` flag on
both half-edges to simulate a cut or restore. Returns true only if both directions were found, so
a dangling half-edge cannot silently pass.

**`void setDeviceOnline(int index, bool online)`** — Simulated device failure/restore. Traversals
check the flag on both endpoints, so a failed device disappears from reachability without deleting
edges.

**`int onlineDeviceCount()`** — Counts online devices; used by diagnostics and by Prim's
connectivity check.

### 2.2 Graph traversals

**`int graphBfs(int src, int hops[], int parent[], int order[])`** — Breadth-first search. Resets
`hops`/`parent` to `-1`, rejects an invalid/offline source, then uses a fixed array as a FIFO queue.
Each popped vertex goes into `order`; each unseen online neighbour gets `hops[u] + 1`, a parent and
a queue slot. Returns the visited count. O(V + E); the queue array is safe because no vertex is
enqueued twice.

**`static void dfsVisit(int u, int depth, int parent[], int order[], int &count)`** — Recursive
depth-first step. `parent` doubles as the visited marker: `-2` unvisited, `-1` root, otherwise the
DFS parent. Recurses over active links to online devices.

**`int graphDfs(int src, int order[], int parent[])`** — Initialises the markers, validates the
source and calls `dfsVisit`, returning the visit count.

**`int graphDijkstra(int src, int dist[], int parent[], int order[])`** — Shortest paths by total
latency. Initialises `dist = -1` (unreachable); each round selects the unfinished online vertex with
the smallest known distance by a full scan (O(V²), no STL heap), marks it done, records it in
`order`, and relaxes its active edges. `parent[]` feeds `buildPath`. Early-exits when nothing is
reachable.

**`int graphPrim(int start, int mstU[], int mstV[], int mstW[])`** — Minimum spanning tree over
online devices. `minCost` holds the cheapest known edge into each vertex (`-1` = infinite); each
round selects the cheapest unused vertex, records the chosen edge (except the start), and relaxes
active neighbours. Returns the edge count; fewer than `onlineDeviceCount() - 1` means the online
graph is disconnected.

**`static bool appendPath(int v, int src, const int parent[], string &out)`** — Recursively walks
parents from `v` back to `src`, appending ids on the way out so the string reads source-first.
Returns false when the chain is broken (unreachable).

**`string buildPath(int src, int dst, const int parent[])`** — Validates both indices and returns
`""` or the `src -> ... -> dst` string produced by `appendPath`.

### 2.3 Hash table (separate chaining)

**`int hashIpIndex(const string &ip)`** — DJB2-style hash: `h = h * 33 + c` starting at 5381,
modulo `HASH_SIZE`. The prime modulus spreads similar IP strings across buckets.

**`static void freeEventList(EventPtr *p)`** — Deletes a whole linked event-index list. Shared by
`hashClear`, `hashRemoveIp` and `clearTimeSubtree` so the deletion loop exists once.

**`void hashClear()`** — Frees every entry and its event list, nulls the buckets and resets the
entry count; the reset used before re-indexing.

**`void hashInsertEvent(const string &ip, int eventIndex)`** — Finds or creates the bucket entry,
refuses a duplicate event index by scanning its list, then head-inserts a new `EventPtr` (O(1)).
Head insertion keeps per-IP lists newest-first, which is why collectors reverse them.

**`HashEntry *hashFind(const string &ip)`** — The core lookup: bucket, then chain walk comparing
keys; returns the entry or `NULL`. O(1) average, O(chain) worst.

**`int hashEventCount(const string &ip)`** — One lookup plus a list walk; the event count for an IP.

**`int hashRemoveIp(const string &ip)`** — Finds the entry with a `prev` pointer, counts and frees
its events via `freeEventList`, unlinks it (handling head removal), decrements the count and returns
the number of event links removed.

**`void hashAddAlert(const string &ip)`** — Increments an IP's alert counter, creating an entry with
an empty event list when the IP has no events indexed. This keeps "alerts linked to this IP" O(1).

**`void hashClearAlertCounts()`** — Zeroes every entry's `alertCount` before a detection run
rebuilds them, preventing accumulation across runs.

**`int hashMaxChainLength()`** / **`int hashUsedBuckets()`** — Load-factor diagnostics: the longest
chain and how many buckets are non-empty.

### 2.4 Time-indexed AVL tree

**`int avlHeight(TimeNode *n)`** — Cached height, with the convention that an empty tree is `-1`
and a leaf is `0` (null-safe).

**`int avlBalance(TimeNode *n)`** — Balance factor = left height − right height, null-safe.

**`static void updateHeight(TimeNode *n)`** — Recomputes `height = 1 + max(left, right)`; must run
bottom-up after any structural change.

**`static TimeNode *rotateRightTree(TimeNode *root)`** / **`rotateLeftTree`** — The two AVL
rotations. Each promotes a child to the subtree root, re-adopts the middle subtree, and updates the
lower node's height first.

**`static TimeNode *rebalanceTree(TimeNode *root)`** — Standard AVL fix-up: refresh height, inspect
the balance factor, and apply the correct single or double rotation for |bf| > 1; otherwise return
the node unchanged.

**`static TimeNode *insertTimeNode(TimeNode *root, int time, int eventIndex)`** — Recursive BST
insert. A null slot allocates a node with a one-event list and increments `avlNodes`; smaller/larger
keys recurse; **equal keys do not create a node** — the event is head-inserted into the existing
node's list and the tree shape is untouched. Rebalances on the way back up.

**`void avlInsert(int time, int eventIndex)`** — Public wrapper updating `avlRoot`.

**`static TimeNode *minTimeNode(TimeNode *n)`** — Leftmost node, used for deletion's successor.

**`static EventPtr *removeEventFromList(EventPtr *list, int eventIndex, bool &removed)`** —
Iteratively unlinks one event index from a node's list, setting `removed` if found.

**`static TimeNode *removeMinNode(TimeNode *root)`** — Removes the smallest node of a subtree for
the two-children case; the caller has already copied its event list into the successor position, so
only the node is freed. Rebalances on the way back.

**`static TimeNode *removeTimeNode(TimeNode *root, int time, int eventIndex, bool &removed)`** —
Recursive delete of one event at one timestamp: descends by key, removes the event from the list,
keeps the node if other events remain, splices a single child, or copies the successor's time/list
and deletes it. `avlNodes` tracks the count.

**`bool avlRemove(int time, int eventIndex)`** — Public wrapper returning whether the event was
removed.

**`TimeNode *avlFindTime(int time)`** — Iterative timestamp search.

**`static void clearTimeSubtree(TimeNode *n)`** / **`void avlClear()`** — Post-order free of the
tree (children, event list, node) and the public reset of root/count.

**`int avlNodeCount()`** — Returns the maintained `avlNodes` counter (one per distinct timestamp).

**`static void rangeCollect(TimeNode *n, int lo, int hi, int out[], int &count)`** — In-order range
collection with pruning: skip the left subtree when `time <= lo`, the right when `time >= hi`, and
collect every event of in-range nodes, capped at `MAX_EVENTS`. Pruning makes the query
O(log n + k).

**`int avlRange(int t1, int t2, int out[])`** — Swaps reversed bounds and returns the collected
event count.

### 2.5 Linked FIFO queue

**`void queueClear()`** / **`int queueSize()`** — Reset and O(1) size.

**`void enqueueEvent(int eventIndex)`** — Appends at the rear; the first node becomes both front
and rear. O(1).

**`int dequeueEvent()`** — Removes at the front, returns `-1` when empty, clears the rear when the
last element leaves, and decrements the count. O(1).

### 2.6 Merge sort and binary search

**`static void mergeRange(int left, int mid, int right)`** — Merges two sorted runs comparing time
first and id second (a total order, which keeps the result deterministic). Copies tails, then writes
the buffer back into `events[]`.

**`static void mergeSortRec(int left, int right)`** — Classic divide-and-conquer on index bounds.

**`void mergeSortEvents()`** — Traces and sorts the event array when it has more than one element.
O(n log n) guaranteed.

**`static int boundTime(int minute, bool upper)`** — One binary search for both bounds: returns the
first index with time ≥ minute (or > minute when `upper`). The invariant `lo..hi` brackets the
answer, each step halves it.

**`int lowerBoundTime(int minute)`** / **`int upperBoundTime(int minute)`** — Thin wrappers; together
they delimit exactly the events of one minute.

**`int linearSearchEventById(int id)`** — Scans for an id, returning its index or `-1`. O(n), used
when only the id is known (the array is sorted by time, not id).

### 2.7 Tries

**`static int trieCharIndex(char c)`** / **`trieCharFromIndex(int i)`** — Map characters to slots
(`0–9` → 0–9, `.` → 10, `:` → 11, else `-1`) and back. This mapping is why `TRIE_ALPHA` is 12.

**`static bool trieHasChildren(TrieNode *n)`** — Whether any child slot is occupied; removal uses
it to decide pruning.

**`static void clearTrieNodes(TrieNode *n)`** / **`void trieClear(TrieNode *&root)`** — Post-order
free and the reference-based reset (the reference is essential: by value the caller would keep a
dangling root).

**`bool trieInsert(TrieNode *&root, const string &key)`** — Creates the root lazily, walks/creates
one node per character, rejects invalid characters, and marks the last node `isEnd`. Returns whether
the key was new. Prefix keys need no special handling: any node may be an end marker.

**`bool trieContainsPrefix(TrieNode *root, const string &key)`** — Walks `key` and returns true as
soon as an `isEnd` node is met: exactly "is any stored key a prefix of `key`", which is rule R1.

**`static void collectTrieKeys(TrieNode *n, string &current, string out[], int maxOut, int &count)`**
— DFS below a node maintaining the current key (append child char, recurse, erase), copying every
end marker into the output bounded by `maxOut`.

**`int triePrefixSearch(TrieNode *root, const string &prefix, string out[], int maxOut)`** — Walks
the prefix down the trie (aborting on a bad/missing character), then collects all stored keys below.

**`static TrieNode *removeTrieNode(TrieNode *node, const string &key, int pos, bool &removed)`** —
Recursive removal: clears the end marker at the key's end, then prunes nodes that are neither end
markers nor have children while returning up the chain.

**`bool trieRemove(TrieNode *&root, const string &key)`** / **`trieNodeCount`** /
**`trieKeyCount`** (via `countTrieNodes`/`countTrieKeys`) — Public removal and diagnostics counts.

### 2.8 Alert priority queue (min-heap of alert indices)

**`static bool alertComesFirst(int a, int b)`** — The single priority predicate: higher severity
first, then earlier event time, then lower alert id. It defines the entire queue order and is also
reused by the insertion sort.

**`void alertHeapClear()`** / **`int alertHeapSize()`** / **`int alertHeapPeek()`** — Empty the heap,
query its size, and read the most urgent alert index without removing it (`-1` when empty).

**`static void swapInt(int &a, int &b)`** — Three-line swap shared by heap push/pop.

**`void alertHeapPush(int alertIndex)`** — Appends the index and sifts up while it comes before its
parent `(i-1)/2`. Bounds-checked against invalid indices and a full heap. O(log n).

**`int alertHeapPop()`** — Moves the last element to the root, shrinks, and sifts down choosing the
better child until the heap property holds. Returns the popped index (`-1` when empty). O(log n).

**`void rebuildAlertHeap()`** — Recomputes the heap from scratch by pushing every **Open** alert.
Status changes rebuild rather than patch, which is simpler and always consistent.

### 2.9 Ranking max heap (RankItem)

**`static bool rankComesFirst(const RankItem &a, const RankItem &b)`** — Higher score first, then
name ascending, so equal scores are stable and readable.

**`static void swapRank(RankItem &a, RankItem &b)`** / **`static void rankSiftDown(RankItem heap[], int n, int i)`**
— Swap helper and the generic max-heap sift-down.

**`void maxHeapBuildRank(RankItem heap[], int n)`** — Floyd's O(n) heap construction from the last
internal node up.

**`void maxHeapPushRank(RankItem heap[], int &n, RankItem item, int capacity)`** — Push with
sift-up, ignoring the item when full.

**`RankItem maxHeapPopRank(RankItem heap[], int &n)`** — Extracts the maximum by moving the last
element to the root and sifting down; returns a default item when empty.

### 2.10 Quick sort and insertion sort

**`static void quickSortRec(RankItem arr[], int low, int high)`** — Lomuto partition with the last
element as pivot: `i` tracks the last element known to precede the pivot, `j` scans and swaps.
Recurses on `[low, i]` and `[i+2, high]` (the pivot is final). Average O(n log n), worst O(n²).

**`void quickSortRanks(RankItem arr[], int low, int high)`** — Public entry to the recursive sort.

**`void insertionSortAlertIndices(int idx[], int n)`** — Insertion sort of alert indices using
`alertComesFirst`: shift larger elements right, then place the key. O(n²) worst but excellent for
small arrays.

### 2.11 Analyst circular queue

State: `analystRing[MAX_ANALYSTS]`, `analystFront`, `analystRear`, `analystRingCount`.

**`void analystRingInit()`** — Resets positions and enqueues analyst indices `0..4`, advancing the
rear modulo the capacity. Used at startup, after defaults restore and after a load.

**`int analystRingSize()`** — Current ring size (5 after init).

**`int analystRingNext()`** — Dequeues the front analyst and immediately re-enqueues the same one at
the rear, so the ring is never consumed; each call rotates by one. Returns `-1` when empty. This is
the circular queue's real job: round-robin assignment of alerts to analysts.

### 2.12 History stack

**`void historyPush(...)`** — Allocates a `HistoryNode` with the action text, alert id, old/new
status, analyst, resolved time, simulated clock values and timestamp, and pushes it on the head of
the stack. Called for every accepted alert change so it can be undone.

**`bool historyPop(HistoryNode &out)`** — Copies the top node's fields into `out`, unlinks and
deletes it; `false` when empty.

**`void historyClear()`** — Frees the whole stack (used by load and by the System reset).

### 2.13 Doubly linked list (event watch list)

**`void dllClear()`** — Frees every node and resets head/tail/count.

**`DNode *dllFindByEventId(int eventId)`** — Linear search by event id (the list has no key index).

**`static bool dllAcceptable(int eventIndex)`** — Validates the event index and rejects duplicates
by id, so a node is created only for a real, unwatched event.

**`static void dllLinkBetween(DNode *prev, DNode *next, DNode *node)`** — The single splice routine:
sets both of the node's pointers, links the neighbours, updates head/tail when a side is `NULL`, and
increments the count. All four insert variants are one call plus their target lookup.

**`DNode *dllInsertFront(int eventIndex)`**, **`dllInsertBack`**, **`dllInsertAfter(targetEventId, eventIndex)`**,
**`dllInsertBefore(...)`** — Validate, allocate, and splice at the requested position; return `NULL`
on rejection.

**`bool dllDeleteByEventId(int eventId)`** — Finds the node, unlinks it in O(1) using its `prev`/`next`
(updating head/tail), deletes it and decrements the count. This O(1) unlink after lookup is what a
doubly linked list buys over the singly linked lists elsewhere.

**`int dllForward(int out[])`** / **`int dllBackward(int out[])`** — Copy event indices from head to
tail (via `next`) or tail to head (via `prev`) into the caller's array, returning the count.

### 2.14 Default topology

**`int initTopology()`** — Clears the graph, adds the 16 seeded devices, then adds the 18 seeded
undirected links by index from a static table (indices refer to the seed order). Returns the device
count so callers can refresh their combos. Uses `addLinkByIndex`, so validation is reused.

### Notes for `structures.cpp`

- **Ownership:** every `new` has a matching `delete` in a clear/remove path (`clearGraph`,
  `hashClear`, `avlClear`, `queueClear`, `trieClear`, `historyClear`, `dllClear`).
- **Index-based references:** adjacency nodes store array positions, so `removeDevice` renumbers.
  Alerts reference events, heaps reference alerts, history references alerts by id.
- **Duplicate timestamps:** the AVL key is the timestamp; equal times share one node with a linked
  event list, keeping the height logarithmic in *distinct* minutes.
- **Total orders:** merge sort (time, id), the alert queue (severity, time, id) and rankings
  (score, name) all break ties deterministically, making runs reproducible.
- **Complexities:** traversals O(V² + E) with array selection; hash O(1) average; AVL O(log n);
  queue/ring/stack O(1); merge sort O(n log n); quick sort O(n log n) average; insertion sort O(n²).

## 3. `monitor.cpp` — the domain logic

This file owns the seeded data, the deterministic generator, the detection rules, the alert
workflow, the analytics queries, the text reports and the file persistence.

### 3.1 Device seeds

**`int deviceSeedCount()`** — Returns the number of built-in device templates (16).

**`void getDeviceSeed(int i, string &id, string &ip, int &type)`** — Bounds-checked copy-out accessor
for template `i` (empty strings and type `-1` when out of range). Topology and generator share it so
events always reference devices that exist.

### 3.2 Enum names

**`const char *eventTypeName(int type)`** / **`const char *severityName(int severity)`** — Map enums
to display text (`login_failed` … `file_access`, `Low` … `Critical`) with an `unknown` fallback so
corrupt values never break printing.

### 3.3 Deterministic generator

**`void resetEvents()`** — Sets `eventCount = 0`; the old elements are unreachable and every derived
index is cleared separately by `generateEvents`.

**`static int nextRand()`** — One 32-bit LCG step (`state = state * 1103515245 + 12345`) returning
bits 16–30. The state is file-scope `static`, so sequences are reproducible and invisible outside
the file. Unsigned arithmetic makes it platform-independent.

**`static int randIn(int low, int high)`** — Inclusive uniform range helper (`low + rand() % span`).

**`static bool addEvent(...)`** — Appends one event when capacity allows: id = `eventCount + 1`
(unique and 1-based), copies all fields, increments the counter. Returns false at `MAX_EVENTS`,
silently dropping surplus events instead of overflowing.

**`int generateEvents(int count)`** — The full stream: clamps the request to `[100, MAX_EVENTS]`,
resets events, queue, hash, AVL, observed-IP trie and alert system, reseeds the RNG, splits the
total into planted counts (scaled from the 1,200 reference) plus baseline/remainder, emits baseline
traffic (weighted type roll, plausible service, random server destination, 70/30 internal/external
source, random minute of the week), then the five planted patterns (login burst, connection flood,
restricted services, scattered blacklisted activity, ws-03 SQL), merge-sorts by (time, id) and
enqueues everything. It deliberately does **not** reset rules, indicators or topology. Returns the
event count.

**`void enqueueAllEvents()`** — Pushes every event index into the FIFO queue in array order (which
is chronological after the sort).

**`int processEventQueue()`** — Drains the queue: each dequeued index is inserted into the hash
table under both IPs (source, and destination when different), into the AVL time index, and both IPs into
the observed-IP trie. Returns how many events were processed; the guard tolerates stale indices.

### 3.4 Detection rules and alert creation

**`static void setRule(int idx, const char *name, const char *desc, int threshold, int window, int severity)`**
— Fills one rule slot, forcing `id = idx + 1` (the convention the queue and reports rely on) and
`enabled = true`.

**`void resetRules()`** — Installs the six defaults: R1 suspicious indicator (single, High), R2 ≥8
failed logins/10 min (High), R3 ≥25 connections/10 min (Critical), R4 restricted service (High), R5
ws→db SQL (Medium), R6 ≥30 events/30 min (Low). These thresholds produce the documented default
run.

**`void resetAlertSystem()`** — Clears alerts, counters, the simulated clock, the priority queue and
the history stack, and zeroes hash alert counts. It intentionally leaves the analyst ring, rules and
indicators untouched.

**`int addSuspiciousIndicator(const string &ind)`** — Validates (non-empty, capacity, no duplicate),
inserts into the trie, appends to the mirror list and returns its index, or `-1`. The mirror exists
because a trie is for matching, not listing.

**`bool removeSuspiciousIndicator(const string &ind)`** — Finds the mirror entry, removes from the
trie (pruning), compacts the mirror; aborts if the trie no longer has it so both stay consistent.

**`void initDetection()`** — Full detection reset: default rules, interval 5, clear indicators and
install the three seeded ones (`203.0.113.66`, prefix `198.51.100.`, `192.0.2.77`), re-init the
analyst ring, clear alerts.

**`bool isSuspiciousSource(const string &ip)`** — One trie prefix query; the R1 test.

**`bool isRestrictedService(const string &service)`** — telnet/rdp/sql test used by R4 and the
suspicious timeline.

**`static int countRecentEvents(int index, const string &srcIp, int typeFilter, int window)`** —
Windowed count for one source IP: walks backwards from the current event while inside
`[time - window, time]` (safe because events are chronologically sorted) counting matches for IP
and optional type. Cost is proportional to events inside the window, not the array.

**`static int createAlert(int eventIndex, int ruleIndex)`** — The alert factory. Rejects disabled
rules, invalid events, a full alert array. Then duplicate suppression: scanning recent alerts
backwards, the same rule + same source IP within `duplicateInterval` minutes increments
`suppressedAlertCount` and returns `-1`. Otherwise it fills a new alert (slot-based id, event link,
severity/time from the rule and event, Open, no analyst, `raisedTime = simNow`), bumps the hash
count and pushes it into the priority queue.

**`int runDetection()`** — The detection pass: resets alerts (and thus queue/counters), ensures the
incoming queue is drained, then scans events chronologically. Each rule has a cheap precondition
(type or trie test) and, when needed, a windowed count; `createAlert` decides whether it fires.
Returns the alert count.

### 3.5 Alert workflow

**`const char *alertStatusName(int status)`** — Status enum to text.

**`int alertIndexById(int id)`** — Fast path when `alerts[id-1].id == id`, linear fallback otherwise.

**`int processNextAlert()`** — Pops heap entries until a valid, still-Open alert is found (stale
entries are skipped), assigns the next analyst from the circular ring, marks it Investigating, pushes
a history entry and returns its index (`-1` when nothing is left).

**`bool updateAlertStatus(int alertIndex, int newStatus)`** — Rejects invalid indices/statuses and
no-ops. Reopen clears analyst/resolution; Investigating assigns an analyst if missing; closing
advances `simNow` by 15 minutes and records `resolvedTime`. Applies the change, pushes a history
entry with old/new values **including the simulated clock**, and rebuilds the heap.

**`bool undoLastAlertAction()`** — Pops the history stack, restores status, analyst, resolved time
**and `simNow`**, and rebuilds the heap. Returns false when the stack is empty or the alert is gone.

### 3.6 Investigation and analytics

**`int collectEventsForIp(const string &ip, int out[])`** — Hash lookup, copy indices, then reverse
them: the hash list is newest-first, the UI wants chronological. O(k).

**`int collectSuspiciousTimeline(int out[])`** — AVL range over the whole week, keeping events whose
source matches the indicator trie or whose service is restricted.

**`int topAlertIps(RankItem out[], int maxOut)`** — Collects hash entries with alert counts into a
`RankItem` array, heapifies it and pops the top `maxOut`.

**`int rankDeviceVolumes(RankItem out[])`** — Counts events where each device is source or
destination (O(d·n)), fills the array and quick sorts it descending.

**`void alertSeverityCounts(int counts[5])`** / **`alertRuleCounts(int counts[RULE_COUNT])`** /
**`hourlyActivity(int counts[24])`** — Zero and tally alerts by severity/rule, and events by hour of
day (strip the day, divide by 60).

**`int averageResolutionMinutes()`** — Mean of `resolvedTime - raisedTime` over closed alerts with a
valid resolved time, using a `long` accumulator; `-1` when nothing is closed.

**`int sortedAlertsBySeverity(int out[])`** — Fills indices `0..n-1` and insertion-sorts them with
the priority predicate; returns the count.

### 3.7 Reports

**`static string twoDigit(int n)`** / **`static string reportTime(int minutes)`** — Zero-pad and
convert minutes to `D# HH:MM` for report text.

**`static string safeFileToken(const string &s)`** — Keeps alphanumerics, `.`, `-`, `_`, replaces the
rest with `_`, and falls back to `unknown`; prevents invalid or dangerous file names in
`incident_<ip>.txt`.

**`static string analystName(int idx)`** — Analyst index to name with `unassigned` fallback.

**`bool writeIncidentReport(const string &ip, string &fileName)`** — Writes
`incident_<safe ip>.txt`: the subject IP, trie verdict, indexed event count, linked alert count,
first/last seen, every alert whose source is that IP (rule, status, analyst, event), and the
chronological event history. Returns `out.good()`; blanks `fileName` if the file cannot be opened.

**`static void writeSeverityAndRuleCounts(ofstream &out)`** — Shared severity + per-rule block used
by the daily and weekly reports so their formats stay consistent.

**`bool writeDailyReport(int day, string &fileName)`** — Validates day 1–7, writes
`report_daily_D<day>.txt` with the day's window, event totals by type and severity, alerts whose
event time falls on that day, the shared block and the suppressed count.

**`bool writeWeeklyReport(string &fileName)`** — Writes `report_weekly.txt`: totals, suppressed
count, severity/rule blocks, status counts, average resolution, top alert IPs (max heap), device
volumes (quick sort) and hourly activity.

### 3.8 Persistence

**`void rebuildIndexesFromEvents()`** — Clears queue, hash, AVL and observed-IP trie, then re-indexes
every event exactly like `processEventQueue`. Called after a load or a manual event edit so derived
structures agree with `events[]`.

**`bool saveAll(string &message)`** — Writes the six text files: devices (`id ip type online`),
edges (one direction only, count first), events (service `-` when empty), rules (interval then each
rule), indicators, and alerts (header `alerts suppressed simNow` then each record). Any open failure
returns false with the exact message; success fills the standard message.

**`bool loadAll(string &message)`** — Opens all six files first and fails fast if any is missing.
Then, in order: validates and rebuilds the device array (restoring offline flags), the links
(rejecting invalid/duplicate indices), the rules (validating every field), the indicators (through
the normal add API), the events (validating id/time/type/severity) and finally rebuilds the indexes.
Alerts are read last, re-linking each event by id and restoring hash counts, then the counters,
history clear, heap rebuild and analyst ring re-init. Every malformed case returns a specific
message; success reports the loaded counts.

## 4. `main_console.cpp` — the console front end

The console is a thin presentation layer: helpers for input and formatting, one action function per
feature (which prints its own results), one menu loop per module, the scripted demo and `main`.

### 4.1 Input helpers

**`static string trim(const string &s)`** — Strips leading/trailing spaces, tabs and `\r` (the latter matters on Windows CRLF input); returns `""` for all-whitespace strings.

**`static bool parseInt(const string &s, int &out)`** — Strict integer parse: optional sign, at least one digit, digits only after that, magnitude capped at 10⁹ so overflow cannot wrap. Leaves `out` untouched on failure.

**`static bool readInt(const string &prompt, int &out)`** — Prints a prompt, reads one whole line (so nothing is left in the stream for the next prompt), parses it, and prints an invalid-number message. Returns false on parse error or EOF.

**`static int askInt(const string &prompt)`** — Re-prompts until a valid integer arrives.

**`static string readString(const string &prompt)`** — Reads one trimmed line, returning `""` on EOF; used for ids, IPs and names.

### 4.2 Formatting helpers

**`static string padRight(const string &s, int width)`** / **`static string padLeft(int value, int width)`** — Pad or truncate to a field width so table columns align even when a device id or IP is long.

**`static string two(int n)`** / **`static string formatTime(int minutes)`** — Two-digit padding and the `D# HH:MM` conversion shared by every listing.

### 4.3 Events module (Module 2)

**`static void generateAction()`** — Calls `generateEvents(1200)` and prints the count.

**`static void listEvents()`** — Paginated (20 per page) chronological event table; Enter for the next page, `q` to stop, with an empty-state message.

**`static void eventSummary()`** — Counts by type and severity (bounds-checked) and prints the simulated week window.

**`static void printEventHeader()`** / **`static void printEventLine(const Event &e)`** — The shared aligned header and one formatted event row, reused by every event listing.

**`static void printIndexedEvents(const int idx[], int n, const string &title)`** — Prints an arbitrary index list (from hash, binary search, AVL range, …) as a paginated table using the two helpers above; the workhorse of all searches and filters.

**`static bool askTimeWindow(int &start, int &end)`** — Reads start/end day and hour, validates each field, converts to absolute minutes (end includes the whole hour via `+59`) and rejects a reversed window.

**`static void processQueueAction()`** — Drains the FIFO queue into the indexes, with friendly messages for "no events" and "queue already empty".

**`static void searchByIdAction()`** — Linear search by id; prints the array position and full row on success.

**`static void searchIpAction()`** — Hash lookup by IP: copies the linked indices (capped), reverses to chronological, prints them with the linked alert count.

**`static void filterTimeAction()`** — Time-window filter using `lowerBoundTime`/`upperBoundTime` (binary search) and then the index range.

**`static void filterTypeAction()`** / **`static void filterSeverityAction()`** — Linear scans by event type (menu 1–5 mapped to enum 0–4) or severity (1–4), printed through `printIndexedEvents`.

**`static void hashStatsAction()`** — Prints bucket count, entries, used buckets, longest chain, then every non-empty bucket with its chain (`ip (n events) -> ...`), making collisions visible.

**`static void avlSummaryAction()`** — Prints node count (distinct timestamps), height, root timestamp, balance factor, and a reminder that equal timestamps share a node.

**`static void avlDeleteAction()`** — Finds an event by id and removes exactly that event from its timestamp node, explaining that the node survives if others share the minute.

**`static void avlWindowAction()`** — Reads a window and prints it through `avlRange` (in-order, so chronological).

### 4.4 Doubly linked watch-list actions

**`static int dllAskEventIndex(const string &prompt)`** — Reads an event id, resolves it with the linear search and returns the index (or `-1` with a message).

**`static void dllShowAction(bool forward)`** — Prints the watch list head→tail or tail→head as an event table, demonstrating both `next` and `prev` walks.

**`static void dllInsertFrontAction()`**, **`dllInsertBackAction`**, **`dllInsertAfterAction`**, **`dllInsertBeforeAction`** — Validate preconditions, read target/new ids, call the core insert and report success or duplicate/target-missing. The after/before variants require a non-empty list.

**`static void dllDeleteAction()`** / **`dllSearchAction()`** / **`dllClearAction()`** — Remove by id, find by id and report its position from both ends (walking `next` and `prev`), and clear the list with a removed count.

**`static void dllMenu()`** — The nine-option watch-list menu; `readInt` EOF exits the menu so piped input terminates cleanly.

### 4.5 Menus (events + topology)

**`static void eventMenu()`** — Module 2 loop: generate, process, list, summary, searches, filters, hash/AVL views, AVL removal/window and option 14 for the DLL menu.

**`static void showDevices()`** / **`showLinks()`** — Device table (index, id, type, IP, state, degree) and link table (one row per undirected edge, latency, UP/CUT).

**`static void addDeviceAction()`**, **`removeDeviceAction()`**, **`addLinkAction()`**, **`removeLinkAction()`**, **`toggleDeviceAction()`**, **`toggleLinkAction()`** — Read input, delegate to the validating core, and print either success or one generic failure reason. Toggles simulate failures and cable cuts.

**`static void bfsAction()`** / **`dfsAction()`** / **`dijkstraAction()`** / **`primAction()`** / **`connectivityAction()`** — Run the corresponding traversal and print visit orders, hop/latency tables, the shortest path or MST edges with totals, and reachable/unreachable device lists. They warn when an offline source yields nothing or when the graph is disconnected.

**`static void topologyMenu()`** — Module 1 loop with 13 actions.

### 4.6 Detection and alerts display helpers

**`static string analystLabel(int idx)`** / **`ruleLabel(int ruleId)`** — Index/id to display name with fallbacks.

**`static void printAlertHeader()`** / **`printAlertLine(const Alert &a)`** — Aligned alert table header and row.

**`static void listRulesAction()`** / **`showIndicatorsAction()`** / **`addIndicatorAction()`** / **`removeIndicatorAction()`** / **`configureRuleAction()`** / **`duplicateIntervalAction()`** / **`runDetectionAction()`** — Print rules and trie indicators, edit indicators, toggle/retune a rule (validating ranges), set the suppression interval, and run detection with per-rule counts.

**`static void detectionMenu()`** — Module 3 loop, including "restore defaults" (`initDetection`).

**`static void alertsSummaryAction()`** / **`listAlertsByIdAction()`** / **`listAlertsBySeverityAction()`** / **`peekAlertQueueAction()`** / **`processNextAlertAction()`** / **`updateAlertStatusAction()`** / **`undoAlertAction()`** / **`showHistoryAction()`** / **`escalationAction()`** — Status/severity summaries, id-order and priority-order listings (the latter through the insertion sort), heap peek/pop, status changes with resolution minute, undo, the history stack dump, and unresolved/escalated alert notifications.

**`static void alertsMenu()`** — Module 4 loop with nine actions.

### 4.7 Investigation (Module 5)

**`static int findDeviceOrIp(const string &text)`** — Resolves a device by id, falling back to IP search.

**`static void printPathTrace(const string &a, const string &b)`** — Runs Dijkstra between two devices (by id or IP) and prints the shortest path with latency, or a no-path/offline message.

**`static void prefixSearchAction()`** — Trie prefix search over observed IPs, enriched per match with hash event and alert counts.

**`static void deviceNeighborsAction()`** — Adjacency-list neighbour table plus how many events mention the device.

**`static void compareDeviceVolumesAction()`** / **`incidentReportAction()`** — Quick-sorted device volumes, and writing the incident report with its file name.

**`static void investigationMenu()`** — Module 5 loop (including the AVL suspicious timeline).

### 4.8 Analytics (Module 6)

**`static void topIpsAction()`** / **`alertsBySeverityAction()`** / **`alertsByRuleAction()`** / **`hourlyActivityAction()`** / **`averageResolutionAction()`** / **`dailyReportAction()`** / **`weeklyReportAction()`** — Print the max-heap ranking, severity/rule counts, an ASCII hourly histogram scaled to 40 columns, the average resolution time, and write the daily/weekly report files.

**`static void analyticsMenu()`** — Module 6 loop with nine actions.

### 4.9 System menu, demo and entry point

**`static void saveAction()`** / **`loadAction()`** — Call `saveAll`/`loadAll` and print their message (prefixed on failure).

**`static void systemMenu()`** — Save, load, reload the default topology, and restore detection defaults.

**`static void demoStep(int n, int total, const string &title)`** — Uniform "DEMO STEP n/total" banner.

**`static void runFullDemo()`** — The 8-step scripted tour: fresh network + 1,200 events + queue processing with statistics; shortest path before failure; link cut and alternative path then restore; detection with severity totals and the top priority alert; process three alerts, resolve one, mark one false positive, show history depth; investigate an IP and run a trie prefix search; suspicious timeline; analytics, incident report, weekly report and save.

**`int main()`** — Prints the banner, initialises detection and topology, then loops over the main menu (1–8 plus 0). EOF breaks the loop so piped input terminates cleanly, and before exiting it frees every global structure (graph, tries, hash, AVL, queue, history, alert heap) and prints "Goodbye.".

---

## 5. Cross-cutting notes

- **Layering:** `main_console.cpp` → `monitor.cpp` → `structures.cpp` → `monitor.h`. No lower layer
  includes a higher one, which is what lets the same core serve the console and the web port.
- **Error style:** mutators return `-1`/`false` and print nothing; the UI layer turns that into a
  single user-facing message. Loaders fill a `message` with the exact reason.
- **Determinism:** one seeded LCG, a fixed event sort order, and total orders in the alert queue and
  rankings mean every run with the same inputs is identical.
- **Ownership:** all dynamic memory lives in the global structures and is released by the `clear`
  functions, called by `main` before exit and by the reset paths between runs.
- **Complexity hot spots:** windowed rule counts are O(events in window) per candidate; Dijkstra/Prim
  are O(V² + E) because they use linear selection; hash and trie operations are O(1)/O(L) average.

