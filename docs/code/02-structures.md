> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

# Chapter 02 — The Hand-Written Data Structures

`structures.cpp` is where every data structure required by the assignment lives: the weighted
adjacency-list graph with BFS/DFS/Dijkstra/Prim, the separate-chaining hash table, the
time-indexed AVL tree, the linked FIFO queue, the tries, the alert priority queue, the ranking
max heap, the analyst circular queue, the history stack, and all sorts and searches. It only
depends on `monitor.h` for the data model and `trace.h` for the step records the GUI replays.

The file is 1,303 lines; this chapter is written in three parts but merged into one table so the
line ranges stay strictly ascending and gapless. Line numbers are 1-based and match the committed
file.

## `structures.cpp` — graph, hash, AVL, queue, tries, heaps, sorts, ring, stack (1303 lines)

Everything in this file manipulates the global arrays declared in `monitor.h`. There are no C++
classes: state is global, helper functions are `static` (internal linkage), and recursion is used
wherever it is the natural expression (AVL, trie, merge sort, quick sort, path building).

| Lines | Code | Explanation |
|---|---|---|
| 1–2 | `#include "monitor.h"` … `#include "trace.h"` | Pulls in the shared data model and the trace hook. No container or algorithm headers are needed because every structure is hand-written. |
| 3–8 | `// MODULE 1 - NETWORK TOPOLOGY GRAPH (adjacency list)` … `// ==========` | Section banner: the topology is an undirected weighted graph, and every traversal deliberately ignores offline devices and cut links. |
| 9–11 | `Device devices[MAX_DEVICES];` … `int deviceCount = 0;` | The graph's storage: a fixed array of vertices plus the number of slots in use. Global because both front ends and every module share the same network state. |
| 12–21 | `const char *deviceTypeName(int type) {` … `return "Unknown";` | Maps a `DeviceType` to display text. The fallthrough `return "Unknown"` handles corrupted or out-of-range values instead of leaving the function without a return path. |
| 22–34 | `void clearGraph() {` … `}` | Frees every adjacency node of every device (saving `p->next` before `delete p`), then resets each `Device` slot with a fresh default object and zeroes the counter. Used before rebuilding the topology or restoring defaults; without it the linked lists would leak. |
| 35–40 | `int findDevice(const string &id) {` … `return -1;` | Linear search by device id over at most 20 slots. `-1` is the "not found" sentinel used by every caller. |
| 41–46 | `int findDeviceByIp(const string &ip) {` … `return -1;` | Same scan keyed by IP address, needed because events carry IPs while topology operations use device ids. |
| 47–52 | `static bool hasBlankChar(const string &s) {` … `}` | Rejects whitespace inside ids/IPs. This matters because the text save format is whitespace-separated: an id with a space would corrupt `devices.txt`. |
| 53–68 | `int addDevice(const string &id, const string &ip, int type) {` … `}` | Validates (non-empty, no blanks, valid type, unique id, unique IP, capacity) before appending. Every rejection returns `-1` and leaves the graph untouched, so callers can show a single "could not add" message. On success it fills the next slot, marks the device online, emits a trace step and returns its index. |
| 69–86 | `static int removeAdjNodes(int from, int to) {` … `}` | Unlinks and frees every adjacency node from `from` pointing at `to` using a `prev` pointer for the singly linked list, returning how many edges were removed. Called twice (both directions) by `removeLink` and for every other device by `removeDevice`. |
| 87–113 | `bool removeDevice(const string &id) {` … `}` | Removes one vertex: frees its own adjacency list, removes all edges pointing at it from other lists, **shifts indices down** (`n->to--` when `n->to > idx`) because the array compacts, shifts the `devices[]` slots left, clears the last slot and decrements the count. Index fixups are essential: adjacency nodes store array positions, not pointers to vertices. |
| 114–136 | `bool addLinkByIndex(int a, int b, int latency) {` … `}` | Adds an undirected weighted edge. Rejects out-of-range indices, self loops, non-positive latency and duplicates (scanning `a`'s list is enough), then allocates **two** `AdjNode`s, one in each endpoint's list (head insertion, O(1)), and traces both directions. |
| 137–142 | `bool addLink(const string &a, const string &b, int latency) {` … `}` | Name-based wrapper: resolves both ids to indices and delegates. Returns false if either id is unknown. |
| 143–152 | `bool removeLink(const string &a, const string &b) {` … `}` | Resolves both devices and removes both directed adjacency nodes; returns true only if at least one existed. |
| 153–165 | `bool setLinkActive(const string &a, const string &b, bool up) {` … `}` | Simulates a cable cut or restore by flipping `active` on both half-edges. It reports success only when both directions were found, so a dangling half-edge cannot silently pass. |
| 166–171 | `void setDeviceOnline(int index, bool online) {` … `}` | Simulated device failure/restore. Traversals check `online` on both endpoints, so a failed device disappears from reachability without deleting any edges. |
| 172–177 | `int onlineDeviceCount() {` … `}` | Counts online devices; used for the "x / y devices online" diagnostics and for Prim's connectivity check. |
| 178–209 | `int graphBfs(int src, int hops[], int parent[], int order[]) {` … `}` | Breadth-first search from `src`. Initialises all `hops`/`parent` to `-1`, bails out if the source is invalid or offline, then uses a fixed array as a FIFO queue (`front`/`back`). Each popped vertex is appended to `order`; each unseen online neighbour gets `hops[u] + 1`, a parent and a queue slot. Returns the visited count. Queue array is `MAX_DEVICES` because no vertex is enqueued twice. |
| 210–236 | `static void dfsVisit(...)` … `}` | Depth-first search. `parent` doubles as the visited marker: `-2` = unvisited, `-1` = root, otherwise the DFS parent. `dfsVisit` recurses depth-first over active links to online devices; `graphDfs` initialises the markers, checks the source and returns the visit count. |
| 237–280 | `int graphDijkstra(int src, int dist[], int parent[], int order[]) {` … `}` | Shortest paths by total latency. Initialises `dist = -1` (unreachable), `done = false`, then repeats: pick the unfinished online vertex with the smallest known distance by scanning all devices (O(V²), no STL heap), mark it done, append to `order`, and **relax** every active edge (`nd = dist[u] + latency`; update when `dist[v]` is unknown or larger). `parent[]` records the predecessor used by `buildPath`. Stops early when no reachable vertex remains. |
| 281–327 | `int graphPrim(int start, int mstU[], int mstV[], int mstW[]) {` … `}` | Minimum spanning tree over online devices. `minCost` is the cheapest known edge into each vertex (`-1` = infinite), `parent` its other endpoint. Each round selects the cheapest unused vertex, records the chosen edge into the `mst*` arrays (except for the start), then relaxes its active neighbours. Returns the number of tree edges; fewer than `onlineDeviceCount() - 1` means the online graph is disconnected. |
| 328–346 | `static bool appendPath(...)` … `}` | Path reconstruction. `appendPath` recurses from the destination back to the source through `parent[]`, appending ids on the way out, so the resulting string reads `src -> ... -> dst`. `buildPath` validates both indices and returns `""` when the destination is unreachable (a negative parent breaks the chain). |
| 347–351 | `// MODULE 2 - HASH TABLE ...` | Section banner for the indexing structures. |
| 352–362 | `HashEntry *hashTable[HASH_SIZE] = {NULL};` … `}` | Hash table globals and the hash function: a 32-bit DJB2-style hash (`h = h * 33 + c`, starting at 5381) reduced modulo the prime `HASH_SIZE`. Prime modulus spreads similar IP strings over different buckets. |
| 363–381 | `void hashClear() {` … `}` | Frees every entry and every `EventPtr` in every bucket chain, nulls the buckets and resets the count. This is the reset used by `generateEvents` before re-indexing. |
| 382–389 | `static HashEntry *findEntryNoTrace(...)` | Untraced lookup used internally (e.g. by `hashAddAlert`) to avoid polluting the Displays trace with bookkeeping. Returns the bucket index and probe count through references. |
| 390–427 | `void hashInsertEvent(const string &ip, int eventIndex) {` … `}` | Inserts one event index under an IP key. Walks the chain with probe tracing; creates a head-inserted entry when absent; refuses duplicates by scanning the event list; otherwise head-inserts a new `EventPtr` (O(1)) and closes the trace session. Head insertion keeps the per-IP list in reverse insertion order, which is why `collectEventsForIp` sorts afterwards. |
| 428–448 | `HashEntry *hashFind(const string &ip) {` … `}` | The core lookup: compute the bucket, walk the chain comparing keys, trace found/collision/not-found, return the entry or `NULL`. Average O(1), worst O(chain length). |
| 449–455 | `int hashEventCount(const string &ip) {` … `}` | Counts an IP's linked event indices by walking its `EventPtr` list after one lookup. Used by the investigation and trie-prefix views. |
| 456–479 | `int hashRemoveIp(const string &ip) {` … `}` | Deletes an IP entry: finds it with a `prev` pointer, frees its event list (counting the links), unlinks it from the bucket chain (handling head removal), decrements the entry count and returns the number of removed event links. |
| 480–492 | `void hashAddAlert(const string &ip) {` … `}` | Increments the alert counter for an IP, creating a hash entry (with an empty event list) if the IP is not indexed yet. This is how "alerts linked to this IP" stays O(1) instead of scanning all alerts. |
| 493–497 | `void hashClearAlertCounts() {` … `}` | Zeroes every entry's `alertCount`. Called before a detection run rebuilds the counts so they never accumulate across runs. |
| 498–507 | `int hashMaxChainLength() {` … `}` | Longest bucket chain; a load-factor health metric shown in the GUI. |
| 508–514 | `int hashUsedBuckets() {` … `}` | Number of non-empty buckets; together with the entry count it describes the table's distribution. |
| 515–520 | `TimeNode *avlRoot = NULL;` … `}` | AVL globals and the height convention: an empty tree (null) has height `-1`, a leaf has height `0`. This makes the balance factor straightforward. |
| 521–524 | `int avlBalance(TimeNode *n) {` … `}` | Balance factor = left height − right height; positive means left-heavy. Null-safe. |
| 525–529 | `static void updateHeight(TimeNode *n) {` … `}` | Recomputes a node's cached height as `1 + max(left, right)`. Must be called after any structural change, bottom-up. |
| 530–531 | `static string avlOp = "insert";` | The current AVL operation name, reused by rotation traces so rotate steps are attributed to insert or remove. Static mutable state is acceptable here because the core is single-threaded. |
| 532–542 | `static TimeNode *rotateRightTree(TimeNode *root) {` … `}` | Right rotation for a left-heavy subtree: the left child becomes the new root, the old root adopts its right subtree, and heights are updated **lower node first**. Returns the new subtree root. |
| 543–553 | `static TimeNode *rotateLeftTree(TimeNode *root) {` … `}` | Mirror image for right-heavy subtrees. |
| 554–569 | `static TimeNode *rebalanceTree(TimeNode *root) {` … `}` | Standard AVL fix-up after a structural change: refresh height, inspect the balance factor, and for |bf| > 1 apply the correct single or double rotation (Left-Right / Left-Left, Right-Left / Right-Right). A balanced node is returned unchanged. |
| 570–594 | `static TimeNode *insertTimeNode(TimeNode *root, int time, int eventIndex) {` … `}` | Recursive insert. A null slot allocates a `TimeNode` with a one-element event list and bumps `avlNodes`; smaller/larger times recurse left/right; **equal times do not create a node** — the event is head-inserted into the existing node's list and the tree shape is left untouched. Only the BST recursion tail rebalances on the way back up. |
| 595–601 | `void avlInsert(int time, int eventIndex) {` … `}` | Public wrapper: sets the operation name, opens a trace session, updates the root and closes it. |
| 602–606 | `static TimeNode *minTimeNode(TimeNode *n) {` … `}` | Leftmost (smallest) node of a subtree, used to find the in-order successor during deletion. |
| 607–618 | `static EventPtr *removeEventFromList(...)` | Recursively removes one event index from a node's linked list, setting a `removed` flag and returning the new list head. If the index is not present the list is rebuilt unchanged. |
| 619–629 | `static TimeNode *removeMinNode(TimeNode *root) {` … `}` | Removes the smallest node of a subtree for the two-children deletion case. The caller has already copied that node's event list into the successor position, so only the node itself is freed. Rebalances on the way back. |
| 630–666 | `static TimeNode *removeTimeNode(...)` | Recursive AVL delete of one event at one time. It descends by key, removes the event from the node's list, and: keeps the node if other events remain; splices a single child otherwise; for two children copies the successor's time and list and deletes the successor. `avlNodes` tracks the node count. |
| 667–676 | `bool avlRemove(int time, int eventIndex) {` … `}` | Public wrapper around the deletion, returning whether the event was found and removed. Used by the Events page "remove timestamp" action and by queue re-indexing. |
| 677–686 | `TimeNode *avlFindTime(int time) {` … `}` | Iterative BST search for a timestamp; returns the node holding that minute's events or `NULL`. |
| 687–699 | `static void clearTimeSubtree(TimeNode *n) {` … `}` | Post-order free of an entire subtree: children first, then the event list, then the node itself. |
| 700–705 | `void avlClear() {` … `}` | Empties the tree and resets the node counter. Called by `generateEvents` and by the System page's index rebuild. |
| 706–712 | `static int countTimeNodes(TimeNode *n)` … `int avlNodeCount() { return countTimeNodes(avlRoot); }` | Recursive node count (each node is one distinct timestamp). |
| 713–724 | `static void rangeCollect(...)` | In-order range collection with early pruning: skip the left subtree when `n->time <= lo`, skip the right subtree when `n->time >= hi`, and collect all events of every node inside `[lo, hi]`, capped at `MAX_EVENTS`. Pruning is what makes a range query cost O(log n + k) instead of a full traversal. |
| 725–733 | `int avlRange(int t1, int t2, int out[]) {` … `}` | Public range query that swaps reversed bounds, traces the operation and returns the number of collected events. |
| 734–738 | `QueueNode *queueFront = NULL;` … `int queueCount = 0;` | FIFO queue state: front for dequeue, rear for enqueue, count for O(1) size. |
| 739–749 | `void queueClear() {` … `}` | Frees every node and resets front/rear/count. |
| 750–757 | `void enqueueEvent(int eventIndex) {` … `}` | Append at the rear: a new node becomes both front and rear for the first element, otherwise it is linked after the current rear. O(1). Traced with the event's source IP. |
| 758–772 | `int dequeueEvent() {` … `}` | Remove at the front. Returns `-1` when empty (with a trace step), clears the rear when the last element leaves, frees the node and decrements the count. O(1). |
| 773–774 | `int queueSize() { return queueCount; }` | O(1) size accessor for the GUI and console. |
| 775–777 | `// merge sort: events by time, then id` … `static Event mergeBuffer[MAX_EVENTS];` | Auxiliary buffer for merge sort. Allocating it once at file scope avoids copying 1,500 events per merge call and keeps the sort allocation-free. |
| 778–794 | `static void mergeRange(int left, int mid, int right) {` … `}` | Merges two sorted runs. The comparison is total: earlier time first, and on equal times the smaller id first, which makes the sort deterministic and the binary searches meaningful. Remaining tails are copied, then the buffer is written back into `events[]`. |
| 795–802 | `static void mergeSortRec(int left, int right) {` … `}` | Classic divide-and-conquer: a one-element range is sorted; otherwise split at the midpoint, sort both halves recursively and merge. O(n log n) time, O(n) extra space. |
| 803–808 | `void mergeSortEvents() {` … `}` | Public wrapper that traces the sort and skips the work for 0 or 1 events. |
| 809–823 | `int lowerBoundTime(int minute) {` … `}` | Binary search over the sorted `events[]`: first index whose time is ≥ `minute`. Invariant `lo..hi` brackets the answer; each step halves it. Returns `eventCount` when every event is earlier. |
| 824–833 | `int upperBoundTime(int minute) {` … `}` | Same with `<=`: first index whose time is strictly greater. Together `[lowerBoundTime(t), upperBoundTime(t))` is exactly the set of events at minute `t`. |
| 834–849 | `int linearSearchEventById(int id) {` … `}` | Scans `events[]` comparing ids, tracing each comparison, returning the index or `-1`. O(n), used when only the id is known (the array is sorted by time, not id). |

| 850–855 | `// MODULE 3 - TRIE (IP-prefix matching)` … `TrieNode *suspiciousTrie = NULL;` | Section banner and the two trie roots: one for every observed IP, one for suspicious indicators. |
| 856–862 | `static int trieCharIndex(char c) {` … `}` | Maps a character to a child slot: `0`–`9` → 0–9, `.` → 10, `:` → 11, anything else → `-1` (rejected). This is why `TRIE_ALPHA` is 12. |
| 863–868 | `static char trieCharFromIndex(int i) {` … `}` | Inverse mapping used when reconstructing keys during prefix collection and counting. |
| 869–873 | `static bool trieHasChildren(TrieNode *n) {` … `}` | Tells whether a node still has any child; used by removal to decide whether the node can be pruned. |
| 874–879 | `static void clearTrieNodes(TrieNode *n) {` … `}` | Post-order free of a trie subtree. |
| 880–884 | `void trieClear(TrieNode *&root) {` … `}` | Clears a trie through a reference so the caller's root pointer becomes `NULL` (the reference parameter is essential: passing by value would leave a dangling root). |
| 885–911 | `bool trieInsert(TrieNode *&root, const string &key) {` … `}` | Creates the root lazily, walks/creates one node per character, rejects invalid characters, then marks the final node `isEnd`. Returns whether the key was new, so callers can report duplicates. A prefix key needs no special handling: any node may be an end marker. |
| 912–924 | `bool trieContainsPrefix(TrieNode *root, const string &key) {` … `}` | Checks whether any **stored** key is a prefix of `key` by walking down `key` and returning true as soon as an `isEnd` node is met. That is exactly the suspicious-indicator test: a stored `198.51.100.` matches `198.51.100.23`. |
| 925–938 | `static void collectTrieKeys(...)` | Depth-first enumeration below a node, maintaining the current key string: append the child character, recurse, then erase it. Every `isEnd` node is copied to the output array, bounded by `maxOut`. |
| 939–959 | `int triePrefixSearch(...)` | Walks the prefix down the trie (aborting on an invalid/missing character), then collects every stored key below that node. Used by the investigation page's prefix search over observed IPs. |
| 960–980 | `static TrieNode *removeTrieNode(...)` | Recursive key removal: clears the end marker at the key's last node, then prunes every node that is neither an end marker nor has children, returning `NULL` up the chain. Prefix keys that are prefixes of other keys are therefore preserved correctly. |
| 981–989 | `bool trieRemove(TrieNode *&root, const string &key) {` … `}` | Public wrapper returning whether the key existed. |
| 990–996 | `static int countTrieNodes(TrieNode *n) {` … `}` | Recursive node total for diagnostics. |
| 997–1003 | `static int countTrieKeys(TrieNode *n) {` … `}` | Recursive count of end markers (distinct stored keys). |
| 1004–1006 | `int trieNodeCount(TrieNode *root) ...` … `int trieKeyCount(TrieNode *root) { return countTrieKeys(root); }` | Public wrappers used by the GUI stats labels. |

| 1007–1011 | `// MODULE 4 - ALERT PRIORITY QUEUE, RANK MAX-HEAP,` … `// ==========` | Section banner for the priority queue, ranking heap, analyst ring, history stack and sorts. |
| 1012–1015 | `static int alertHeap[MAX_ALERTS];` … `static int alertHeapCount = 0;` | The priority queue is a binary min-heap of **alert indices** (not alerts): copying indices keeps moves O(1) and the alerts array authoritative. |
| 1016–1023 | `static bool alertComesFirst(int a, int b) {` … `}` | The priority order: higher severity first, then earlier event time, then lower alert id (a total order, so the heap is deterministic). This one predicate defines the whole queue's behaviour. |
| 1024–1028 | `void alertHeapClear() {` … `}` | Empties the heap (the alert array itself is untouched) and traces it. |
| 1029–1030 | `int alertHeapSize() { return alertHeapCount; }` | O(1) size for the KPI cards. |
| 1031–1034 | `int alertHeapPeek() {` … `}` | Returns the most urgent alert index without removing it, or `-1` when empty. |
| 1035–1052 | `void alertHeapPush(int alertIndex) {` … `}` | Insert at the end of the heap array, then sift up: compare with the parent `(i-1)/2`, swap while the new item comes first. Bounds checks reject invalid indices and a full heap. O(log n). |
| 1053–1082 | `int alertHeapPop() {` … `}` | Removes the root: move the last element to the root, shrink, then sift down choosing the better of the two children until the heap property holds. Returns the popped alert index, `-1` when empty. O(log n). |
| 1083–1088 | `void rebuildAlertHeap() {` … `}` | Recomputes the queue from scratch: clear, then push every **Open** alert. Used after detection and after status changes, which is simpler and safer than an in-place update. |
| 1089–1094 | `static bool rankComesFirst(const RankItem &a, const RankItem &b) {` … `}` | Ordering for rankings: higher score first, then name ascending so equal scores are stable and readable. |
| 1095–1106 | `static void rankSiftDown(RankItem heap[], int n, int i, const string &op)` … | Generic max-heap sift-down for `RankItem`, tracing the swaps under the given operation name so both "build" and "pop" replays are coherent. |
| 1107–1112 | `void maxHeapBuildRank(RankItem heap[], int n) {` … `}` | Floyd's O(n) heap construction: sift down every internal node from `n/2 - 1` down to 0. |
| 1113–1128 | `void maxHeapPushRank(...)` | Push with sift-up, ignoring the item when the capacity is reached. Used when incrementally adding candidates. |
| 1129–1139 | `RankItem maxHeapPopRank(RankItem heap[], int &n) {` … `}` | Extract the maximum, move the last element to the root and sift down. Returns a default `RankItem` when empty. Repeated pops produce the ranking in order. |
| 1140–1158 | `static void quickSortRec(RankItem arr[], int low, int high) {` … `}` | Lomuto-partition quick sort with the last element as pivot: `i` tracks the last element known to come before the pivot, `j` scans, swapping when `arr[j]` belongs before it. The pivot is placed at `i + 1` and both sides recurse (`[low, i]` and `[i+2, high]`, since the pivot is final). Average O(n log n), worst O(n²) on adversarial input. |
| 1159–1164 | `void quickSortRanks(RankItem arr[], int low, int high) {` … `}` | Public wrapper that traces the sort session. |
| 1165–1181 | `void insertionSortAlertIndices(int idx[], int n) {` … `}` | Insertion sort of alert indices using the same priority order as the queue: shift larger elements right, then place the key. O(n²) worst case but excellent for small/nearly-sorted arrays, and it is stable in the sense that equal-priority alerts keep their relative order. |
| 1182–1185 | `// analyst circular queue` … `static int analystFront = 0, analystRear = 0, analystRingCount = 0;` | Circular queue state: the ring array, front/rear positions modulo `MAX_ANALYSTS`, and the current count. |
| 1186–1197 | `void analystRingInit() {` … `}` | Resets the positions and enqueues every analyst index `0..MAX_ANALYSTS-1`, advancing the rear modulo the capacity. This is both the initial fill and the reset used on load. |
| 1198–1199 | `int analystRingSize() { return analystRingCount; }` | Number of analysts currently in the ring (always 5 after init). |
| 1200–1221 | `int analystRingNext() {` … `}` | Round-robin assignment: dequeue the front analyst, then immediately enqueue the same analyst at the rear, so the ring is never consumed. Returns `-1` when empty. This is the circular-queue "real job": each new alert goes to the next analyst in rotation. |
| 1222–1225 | `// investigation history stack` … `int historyCount = 0;` | Head pointer of the singly linked stack and its element count. |
| 1226–1243 | `void historyPush(...)` | Allocates a `HistoryNode`, copies every old/new field, pushes it on the head of the stack and increments the count. Called for each accepted alert status change so the change can be undone. |
| 1244–1266 | `bool historyPop(HistoryNode &out) {` … `}` | Pops the top node by copying its fields into `out`, unlinking and deleting it. Returns false when the stack is empty (with a trace step). |
| 1267–1275 | `void historyClear() {` … `}` | Frees the whole stack. Used on load and on the System page reset. |
| 1276–1278 | `// default simulated topology` … `struct DefaultEdge { int a, b, latency; };` | Tiny local struct describing one seeded link by device index + latency. |
| 1279–1303 | `int initTopology() {` … `}` | Builds the default network: clear the graph, add the 16 seeded devices (ids/IPs/types from `getDeviceSeed`), then add the 18 undirected links from a static table using `addLinkByIndex`. The indices refer to the seed order (0 core-router, 1–2 edge switches, 3–8 workstations, 9–13 servers, 14–15 extra routers). Returns the device count so callers can refresh their combos. |

### Notes for `structures.cpp`

- **Memory discipline:** every `new` has a matching `delete` in a clear/remove path (`clearGraph`,
  `hashClear`, `avlClear`, `queueClear`, `trieClear`, `historyClear`). The System page's reset and
  `generateEvents` rely on those functions to avoid leaks between simulation runs.
- **Index-based references:** adjacency nodes store `to` as an array index, so `removeDevice`
  must compact and renumber. Structs that hold indices (alerts → events, heap → alerts) follow
  the same rule: the array is the source of truth.
- **Duplicate timestamps:** the AVL key is the timestamp; equal times share one node with a linked
  event list. This keeps the tree height logarithmic in the number of *distinct* minutes.
- **Total orders everywhere:** merge sort (time, id), the alert queue (severity, time, id), and
  rankings (score, name) all break ties deterministically, which is what makes runs reproducible.
- **Trace boundaries:** public entry points call `traceBegin`/`traceEnd`; internal helpers mostly
  do not, so one session corresponds to one user-visible operation.
- **Complexities:** graph traversals O(V² + E) for Dijkstra/Prim with array scans; hash O(1)
  average; AVL O(log n) per operation; queue/ring/stack O(1); merge sort O(n log n); quick sort
  O(n log n) average; insertion sort O(n²).

