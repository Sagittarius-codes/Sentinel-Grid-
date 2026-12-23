# Sentinel Grid — Flowcharts

These diagrams describe the Phase 1 console core. Mermaid blocks render on GitHub; equivalent
ASCII sketches are included for plain-text viewing.

---

## 1. Overall system flow

```mermaid
flowchart TD
    A[Start: initDetection + initTopology] --> M{Main Menu}
    M -->|1| T[Topology menu: devices, links, BFS, DFS, Dijkstra, Prim]
    M -->|2| EV[Events menu: generate, process queue, view, search, filter, hash/AVL views]
    M -->|3| D[Detection menu: rules, indicators, duplicate interval, run detection]
    M -->|4| AL[Alert menu: peek/process PQ, status updates, undo, history, escalation]
    M -->|5| INV[Investigation menu: IP, prefix, neighbors, path, timeline, incident report]
    M -->|6| AN[Analytics menu: top IPs, counts, volumes, hourly, resolution time, reports]
    M -->|7| SY[System menu: save, load, reload topology, verbose trace, restore defaults]
    M -->|8| DEMO[Full demonstration]
    M -->|0| END[Cleanup and exit]
    T --> M
    EV --> M
    D --> M
    AL --> M
    INV --> M
    AN --> M
    SY --> M
    DEMO --> M
```

```
                    +----------------------------+
                    |  main_console (menus/demo) |
                    +--------------+-------------+
                                   |
      +---------+---------+--------+--------+---------+---------+
      |         |         |        |        |         |         |
   Topology  Events   Detection  Alerts  Investigation Analytics  System
      |         |         |        |        |         |         |
      +----+----+----+----+---+----+----+---+----+----+----+----+
           |             |             |             |
      structures.cpp  monitor.cpp   structures +   reports/files
      (graph, hash,   (generator,   monitor logic
       AVL, tries,     rules,        (PQ, ring,
       heaps, sorts)   workflow)     stack)
```

---

## 2. Event generation and indexing pipeline

```mermaid
flowchart LR
    G[generateEvents count] --> R[Reset events, queue, hash, AVL, ipTrie, alerts]
    R --> S[Seed LCG 20261223]
    S --> B[Add baseline traffic]
    B --> P[Add 5 planted patterns]
    P --> MS[mergeSortEvents by time then id]
    MS --> Q[enqueueAllEvents into linked FIFO queue]
    Q --> U[User: Process incoming event queue]
    U --> DQ{dequeueEvent returns index?}
    DQ -->|yes| H[hashInsertEvent srcIp and dstIp]
    H --> AV[avlInsert time, index]
    AV --> TR[trieInsert ipTrie for both IPs]
    TR --> DQ
    DQ -->|no -1| DONE[Queue empty: 1200 events indexed]
```

ASCII:

```
generateEvents -> reset -> LCG -> baseline + planted -> mergeSort(time,id)
      -> enqueueAllEvents -> [FIFO queue] -> processEventQueue loop:
             dequeue idx -> hash insert src/dst -> AVL insert(time,idx) -> trie insert IPs
      -> all 1,200 events in hash table, time AVL, observed-IP trie
```

Notes:

- `generateEvents()` always rebuilds the whole pipeline from scratch, so results are deterministic.
- Event IDs are assigned at creation, before sorting. `linearSearchEventById` therefore scans the
  sorted array rather than indexing by ID.

---

## 3. Detection: per-event rule evaluation and duplicate suppression

```mermaid
flowchart TD
    START[runDetection] --> RESET[resetAlertSystem: clear alerts, heap, counts, history, simNow=0]
    RESET --> Q{queue not empty?}
    Q -->|yes| PROC[processEventQueue]
    Q -->|no| LOOP
    PROC --> LOOP[i = 0 .. eventCount-1]
    LOOP --> R1{R1 enabled and suspiciousTrie prefix-matches srcIp?}
    R1 -->|yes| CREATE[createAlert i, rule]
    R1 -->|no| R2
    CREATE --> R2{R2 enabled and type login_failed and countRecent >= 8 in 10 min?}
    R2 -->|yes| CREATE2[createAlert i, rule]
    R2 -->|no| R3
    CREATE2 --> R3{R3 enabled and type connection and countRecent >= 25 in 10 min?}
    R3 -->|yes| CREATE3[createAlert i, rule]
    R3 -->|no| R4
    CREATE3 --> R4{R4 enabled and service_access with telnet/rdp/sql?}
    R4 -->|yes| CREATE4[createAlert i, rule]
    R4 -->|no| R5
    CREATE4 --> R5{R5 enabled and ws-* to db-server with sql?}
    R5 -->|yes| CREATE5[createAlert i, rule]
    R5 -->|no| R6
    CREATE5 --> R6{R6 enabled and countRecent any type >= 30 in 30 min?}
    R6 -->|yes| CREATE6[createAlert i, rule]
    R6 -->|no| NEXT[i++]
    CREATE6 --> NEXT
    NEXT --> LOOP
    LOOP -->|done| RET[return alertCount]
```

`createAlert` flow:

```mermaid
flowchart TD
    C[createAlert eventIndex, ruleIndex] --> OK{Rule enabled and alert capacity left?}
    OK -->|no| FAIL[return -1]
    OK -->|yes| DUP{Existing alert with same ruleId and srcIp and event.time - alert.time <= duplicateInterval?}
    DUP -->|yes| SUP[suppressedAlertCount++ ; return -1]
    DUP -->|no| NEW[Fill Alert: id, event, srcIp, rule, severity, time, status Open, raisedTime=simNow]
    NEW --> HASH[hashAddAlert srcIp]
    HASH --> HEAP[alertHeapPush alertIndex]
    HEAP --> RET[return alertIndex]
```

---

## 4. Alert workflow: priority queue, analyst ring, history stack

```mermaid
flowchart TD
    subgraph Ordering
      O1[Higher severity first]
      O2[Then earlier event time]
      O3[Then lower alert ID]
      O1 --> O2 --> O3
    end

    P[processNextAlert] --> POP[alertHeapPop]
    POP --> EMPTY{heap empty?}
    EMPTY -->|yes| NONE[return -1]
    EMPTY -->|no| STALE{top alert still Open?}
    STALE -->|no - stale| POP
    STALE -->|yes| RING[analyst = analystRingNext]
    RING --> SET[status = Investigating, analyst assigned]
    SET --> HIST[historyPush action]
    HIST --> RET[return alert index]

    U[updateAlertStatus idx, newStatus] --> SAME{status already newStatus?}
    SAME -->|yes| UF[return false]
    SAME -->|no| TYPE{newStatus}
    TYPE -->|Open| RO[analyst=-1, resolvedTime=-1]
    TYPE -->|Investigating| RI[assign analyst if none, resolvedTime=-1]
    TYPE -->|Resolved or False Positive| RC[simNow += 15; resolvedTime = simNow]
    RO --> PUSH[historyPush old and new values]
    RI --> PUSH
    RC --> PUSH
    PUSH --> REBUILD[rebuildAlertHeap]
    REBUILD --> TRUE[return true]

    UN[undoLastAlertAction] --> HP[historyPop]
    HP --> HAS{entry popped?}
    HAS -->|no| UFALSE[return false]
    HAS -->|yes| REST[restore alert status, analyst, resolvedTime]
    REST --> REBUILD2[rebuildAlertHeap]
    REBUILD2 --> UTRUE[return true]
```

ASCII sequence for a typical session:

```
Alert min-heap (Open only)        Analyst circular queue          History stack (linked)
 top: #14 Critical flood          [Ayesha, Bilal, Sara, ...]      (empty)
 processNextAlert()  -------------> pop Ayesha, push at rear -----> push "Alert investigated #14"
 top: #1 High failed logins
 processNextAlert()  -------------> pop Bilal  -------------------> push "Alert investigated #1"
 undoLastAlertAction() <------------------------------------------ pop "Alert investigated #1"
   -> alert #1 restored to Open/unassigned, heap rebuilt (#1 back in PQ)
 processNextAlert()  -------------> pop Sara ---------------------> push "Alert investigated #1"
 updateAlertStatus(#1, Resolved) -> simNow 15 --------------------> push "Alert resolved #1"
```

---

## 5. Topology: simulated failure and shortest path

```mermaid
flowchart TD
    S[graphDijkstra src] --> ON{src online?}
    ON -->|no| Z[return 0 reached nodes]
    ON -->|yes| INIT[dist = INF except src = 0; visited = false]
    INIT --> SEL[Pick unvisited online node u with smallest dist]
    SEL --> NONE{u none?}
    NONE -->|yes| OUT[return settlement order]
    NONE -->|no| VIS[Mark u visited; append u to order]
    VIS --> REL[For each adjacency node u->v: skip if cut or v offline]
    REL --> IMP{newDist = dist u + latency < dist v?}
    IMP -->|yes| SET[dist v = newDist; parent v = u]
    IMP -->|no| SEL
    SET --> SEL
    OUT --> PATH[buildPath src, dst, parent]
```

Failure/link-cut behaviour:

```
Device offline  -> excluded from BFS/DFS/Dijkstra/Prim, links to it ignored
Link cut        -> adjacency node active=false, skipped by all traversals
Disconnected    -> BFS/DFS report reachable count; Dijkstra says no active path;
                   Prim returns edges of the start component only and reports
                   "tree covers X of Y online devices"
```

BFS/DFS: standard adjacency-list traversal with visited array; BFS tracks hops and parents, DFS is
recursive preorder. Prim uses the same `O(V²)` array selection as Dijkstra with a `bestEdge` cost
array, skipping cut links and offline devices.

---

## 6. Separate-chaining hash and trie flows

### Hash insert / lookup (per IP)

```mermaid
flowchart LR
    IP[IP string] --> H[bucket = polynomial hash mod 101]
    H --> E[Walk bucket chain comparing keys]
    E --> F{entry found?}
    F -->|yes| USE[Use existing HashEntry]
    F -->|no - insert| NEW[Allocate HashEntry; prepend to bucket; hashEntryCount++]
    NEW --> USE
    USE --> L[Prepend EventPtr cell to entry.events or increment alertCount]
```

- Chain length is expected low (22 IP entries spread over 19 of 101 buckets; longest chain 2).
- Lookup stops at the first matching key in the bucket chain.

### Trie insert / prefix match / remove

```mermaid
flowchart TD
    I[trieInsert key] --> IR{root exists? create}
    IR --> K[For each char: map 0-9 . : to child 0-11]
    K --> BAD{invalid char?}
    BAD -->|yes| IF[return false; tree unchanged up to here]
    BAD -->|no| CH{child exists?}
    CH -->|no| CREATE[create node]
    CH -->|yes| STEP[descend]
    CREATE --> STEP
    STEP --> MARK[At end: isEnd = true; return true if newly added]

    Q[trieContainsPrefix key] --> W[Walk characters of key]
    W --> MISS{missing child?}
    MISS -->|yes| FALSE[return false]
    MISS -->|no| END{isEnd on reached node?}
    END -->|yes| TRUE[return true - a stored indicator is a prefix]
    END -->|no| W

    R[trieRemove key] --> REC[Recursive descend]
    REC --> CLR[Clear isEnd at key node]
    CLR --> PRUNE[While node not end and has no children: delete and return NULL to parent]
```

`triePrefixSearch(ipTrie, prefix)` descends to the prefix node and recursively collects every
`isEnd` key below it (e.g. `10.0.1.` → 7 observed IPs). `trieContainsPrefix(suspiciousTrie, ip)`
checks whether any stored suspicious IP or prefix (e.g. `198.51.100.`) matches the beginning of
the IP.

---

## 7. Time-indexed AVL tree with duplicate timestamps

```mermaid
flowchart TD
    INS[avlInsert time, eventIndex] --> WALK[BST descend: time < node.time left; > right; == equal]
    WALK --> EQM{equal timestamp found?}
    EQM -->|yes| PRE[Prepend EventPtr cell to node.events; no structure change; return]
    EQM -->|no| ATTACH[Attach new TimeNode height 0 at leaf]
    ATTACH --> UP[Walk back up: update heights; balance = h left - h right]
    UP --> ROT{balance > 1 or < -1?}
    ROT -->|no| ROOT[Continue up to root]
    ROT -->|yes| R2[LL / RR / LR / RL rotations; update heights; link subtree back]
    R2 --> ROOT
```

Deletion of one event: find timestamp node, unlink its `EventPtr` cell. If the node still has
other events, stop. Otherwise remove the node like a BST delete (with successor) and rebalance on
the way up. Range query `avlRange(t1, t2)` performs an in-order traversal, pruning subtrees
outside the range, and appends all events of each visited node.

---

## 8. Save / load flow

```mermaid
flowchart TD
    S[saveAll] --> S1[devices.txt: count, id ip type online]
    S1 --> S2[edges.txt: each undirected link once with latency and active]
    S2 --> S3[events.txt: all events with - for empty service]
    S3 --> S4[rules.txt: duplicateInterval + 6 rules]
    S4 --> S5[blacklist.txt: indicators]
    S5 --> S6[alerts.txt: counts, suppressed, simNow, alerts]
    S6 --> OK[Return true + message]

    L[loadAll] --> L0{All six files open?}
    L0 -->|no| LF[message missing files; return false]
    L0 -->|yes| L1[Validate and rebuild topology]
    L1 --> L2[Load rules and indicators; rebuild suspiciousTrie]
    L2 --> L3[Load events into array]
    L3 --> L4[rebuildIndexesFromEvents: queue, hash, AVL, ipTrie]
    L4 --> L5[Load alerts + hash alert counts]
    L5 --> L6[rebuildAlertHeap; analystRingInit; historyClear]
    L6 --> LOK[Return true + summary]
```

Any malformed count, out-of-range field, duplicate device/link, or bad rule line aborts the load
with a specific message.

---

## 9. Full demonstration flow (`runFullDemo`)

```
Step 1: fresh topology + detection + generate 1,200 events + process FIFO queue
Step 2: shortest path ws-04 -> web-server (6 ms)
Step 3: cut db-server <-> web-server; reroute ws-04 -> web-server (8 ms); restore link
Step 4: run detection (34 alerts, 201 suppressed; severity totals; PQ top #14 Critical)
Step 5: process top 3 alerts in PQ order (analysts Ayesha, Bilal, Sara);
        resolve #14 at simulated minute 15; mark #1 False Positive at minute 30;
        show history depth 5 and next PQ top
Step 6: investigate 203.0.113.66 (48 events, 16 alerts, suspicious match yes);
        trie prefix search 198.51.100. -> 198.51.100.23
Step 7: suspicious timeline via AVL in-order (120 events; first 5 printed)
Step 8: analytics: top IPs via max heap, busiest devices via quick sort, average resolution
        time 22 simulated minutes, hourly histogram, incident report, weekly report, saveAll
```
