# Sentinel Grid - Web GUI Demo Script (Tab 1 to Tab 9)

A click-by-click, verified walkthrough of the React GUI, covering every sidebar page in order.
No console commands are needed inside the app, no real network is contacted, and every number
below comes from the default seed `20261223u`.

**Story to tell:** *"A SOC analyst starts with 1,200 events and 34 alerts, confirms the most urgent
attack, traces the attacker, proves one alert is a false positive, exports reports, then inspects
the data structures and saves the state."*

**Time:** 8-10 minutes for the full script. Short version (5-6 minutes): skip the items marked
**(optional)**.

---

## Before you start (30 seconds)

```powershell
cd vite-app
npm run dev
```

1. Open <http://localhost:5173>.
2. Do a **hard refresh** (`Ctrl+F5`, or `Ctrl+Shift+R`) so the app starts in its preloaded state.
3. Do **not** click **Run full demo** in the sidebar for this walkthrough - it changes alert
   counts and statuses. This script starts from the clean preload and reaches its own final state.

**Clean starting state:** 1,200 events, 34 alerts (all Open), 201 duplicates suppressed, simulated
clock 0. If you accidentally change something, hard-refresh and start again.

---

## Run sheet

| # | Tab | What to click | What the audience should see | One-line point |
|---|---|---|---|---|
| 1 | Dashboard | Nothing | 1,200 events, 34 open alerts, 29 high-risk, 201 suppressed | Live SOC snapshot |
| 2 | Topology | BFS from `core-router`; then Dijkstra `ws-04` -> `web-server` | 16 devices, 18 links; 16 reached; 6 ms path | Graph algorithms on the network |
| 3 | Events | `Search IP (hash)`; `Find ID (linear)` | 48 events / 16 alerts for `203.0.113.66`; #1083 at position 209 | Hash index and linear search |
| 4 | Detection | `False-positive demo` | 35 alerts, 204 suppressed, new High alert #33 for `10.0.1.5` | Rules flag without context |
| 5 | Alerts | Triage #14, #1 and mark #33 FP | #14 Resolved, #1 Investigating, #33 False Positive, clock 30, average 22 | Priority queue + workflow |
| 6 | Investigation | IP `10.0.1.5`; prefix `198.51.100.`; timeline; reports | 98 events / 1 FP alert; 1 prefix match; 124 timeline events | Deduce and document the FP |
| 7 | Analytics | Nothing; optionally `Write weekly report` | 1,204 events, 35 alerts, 30 high-risk, 22 min avg | Aggregates and rankings |
| 8 | Dry run | Pick `Min-heap / priority queue` (or `AVL tree`), `Auto run` at 2x | Animated steps + explanation | Data structures made visible |
| 9 | System | `Save state` | Six files listed, bundle downloaded, live diagnostics | Persistence and final state |

---

## 1. Dashboard - the overview

**Do:** Nothing. Let the audience read the top row.

**Expected:**
- **Events indexed:** 1,200
- **Open alerts in queue:** 34
- **High-risk alerts:** 29 (1 Critical, 28 High, 3 Medium)
- **Avg resolution:** `—` (no closed alerts yet)
- **High-priority alerts** table: row 1 is **#14 / Critical / Connection flood / 198.51.100.23 / D4 14:04 / Open**.
- **Operational state** panel: 16 / 16 devices online, 18 / 18 links active, FIFO queue drained,
  hash table 22 IPs across 19 buckets, AVL time index 1,068 nodes (height 10), observed-IP trie
  22 keys / 75 nodes, 201 duplicates suppressed.

**Say:** *"The pipeline is already loaded: 1,200 generated events were queued, indexed, and run
through six detection rules. 34 alerts are open; 201 near-duplicates were suppressed. The top row
is the whole week at a glance."*

---

## 2. Topology - the network under monitoring

**Run BFS (defaults are already correct):**
1. **Algorithm:** `BFS traversal`
2. **Source / start:** `core-router`
3. Click **Run algorithm**.

**Expected:** all **16 device(s)** are reached. The map glows and the panel lists the visit order:
`core-router -> backup-server -> dns-server -> edge-switch-2 -> edge-switch-1 -> file-server ->
db-server -> ws-06 -> ws-05 -> ws-04 -> mail-server -> web-server -> admin-pc -> ws-03 -> ws-02
-> ws-01`.

**Run Dijkstra:**
1. **Algorithm:** `Dijkstra shortest path`
2. **Source / start:** `ws-04`
3. **Destination:** `web-server` (the destination box unlocks for Dijkstra)
4. Click **Run algorithm**.

**Expected:** caption `Dijkstra · 6 ms · ws-04 -> web-server`; the highlighted path is
`ws-04 -> edge-switch-2 -> db-server -> web-server`.

**Say:** *"The topology is an adjacency list, not a picture. BFS reaches every device; Dijkstra
finds the least-latency path - here 6 ms through db-server. That same graph is what the
investigation page uses later."*

**(optional)** Click **Clear highlight**, or switch to **Prim minimum spanning tree** and run it
for another visual.

---

## 3. Events - indexing and searching 1,200 events

**Search by IP:**
1. The Source IP box already contains `203.0.113.66`.
2. Click **Search IP (hash)**.

**Expected:** line reads `Activity for 203.0.113.66 (alerts linked: 16) - 48 events, oldest
first`; the table shows 48 chronological events (first four are #1083, #1089, #1081, #1085, all
failed logins on D2 02:00-02:02).

**Search by ID:**
1. Click **Find ID (linear)** with the default ID `1083`.

**Expected:** `Found event #1083 at array position 209 (linear search)`. The chosen event is
`D2 02:00 · login_failed · Medium · 203.0.113.66 -> 10.0.2.10`, source device `ws-01`.
Click that row to show it in the inspect bar.

**Point out on the right:** Index health - 1,200 events, FIFO queue empty, hash table 22 IPs
across 19 / 101 buckets, longest chain 2, AVL tree 1,068 nodes (height 10, root D4 04:41), trie
22 keys / 75 nodes. Below it, the **Hash buckets & chains** panel shows the separate-chaining
layout live.

**Say:** *"The hash table turns 'all activity for an IP' into a short chain walk; linear search
finds an event ID by scanning the array. Both return the same data the rest of the app uses."*

---

## 4. Detection - rules, suppression, and a future false positive

Look at the four KPI cards first: **34 alerts raised**, **201 duplicates suppressed**,
**29 high-risk**, **34 open in priority queue**.

**Add the benign maintenance scenario:**
1. Click **False-positive demo** (next to `Apply rule changes`).

**Expected toast:** *"False-positive demo: added routine admin-pc -> db-server sql maintenance
events (Day 7 09:00) and re-ran detection. An R4 High alert for 10.0.1.5 appears - investigate it,
deduce it's authorized maintenance, then click 'Mark FP'."*

**Expected after the click:**
- **Alerts raised:** 35 (34 open -> 35 open)
- **Duplicates suppressed:** 204
- **High-risk alerts:** 30 (1 Critical, 29 High, 3 Medium)
- **Rule table / chart:** R4 Restricted service access rises from 9 to **10**
- 4 new events are added (total **1,204**), from `admin-pc` (`10.0.1.5`) to `db-server`
  (`10.0.2.20`) on Day 7 at 09:00, 09:01, 09:02 and 09:04, all `sql` service access.
- One alert is created for these events: **#33, High, R4 Restricted service access**. The other
  three are suppressed as duplicates.

**Say:** *"R4 flags any SQL, RDP or Telnet access. That is useful but blind to context: these four
SQL events come from admin-pc in a four-minute window on Day 7 at 09:00. R4 cannot know it is
scheduled maintenance, so it raises a High alert. A good analyst checks the evidence before
closing it - we will do exactly that on the Investigation tab."*

**Note:** Do not click **Restore defaults** here - it clears alerts and would break the rest of
the walkthrough.

---

## 5. Alerts - priority queue, analyst ring, undo, and closing

You should now have **35 alerts, 35 open in PQ**, simulated clock **0 min**. Fresh alert table:
35 rows, priority order checked.

1. Click **Peek Next**.
   - **Expected toast:** next priority alert is **#14 [Critical] Connection flood from 198.51.100.23**.
   - The selected card on the right shows **Alert #14**.

2. Click **Process Next Alert**.
   - **Expected:** #14 becomes **Investigating**, assigned **Ayesha Khan** (first analyst in the
     5-slot circular ring). PQ now holds **34** open alerts.

3. Click **Resolve**.
   - **Expected toast:** *"Alert #14 is now Resolved at simulated minute 15."*
   - Header shows **1 investigating · 1 closed**; simulated clock **15 min**.

4. Click **Undo Last**.
   - **Expected:** #14 goes back to **Investigating**, resolved time is cleared, clock rewinds to
     **0 min**, and PQ returns to **34**. Point at the history stack: it popped the resolve entry.

5. Click **Resolve** again.
   - **Expected:** #14 Resolved at simulated minute **15** again.

6. Click **Process Next Alert**.
   - **Expected:** next priority open alert is **#1 [High] Suspicious IP indicator from
     203.0.113.66**, event #1083. It becomes **Investigating**, assigned **Bilal Ahmed** (second
     analyst in the ring). PQ holds **33** open alerts.

7. **Mark the maintenance alert as a false positive:**
   - Scroll the alerts table (not the whole page) down near the bottom.
   - Find **#33 · High · R4 Restricted service access · 10.0.1.5 · event #1201 · D7 09:00**.
   - Click **Mark FP** in that row's **Quick action** column.
   - **Expected toast:** *"Alert #33 marked False Positive - closed and removed from the open
     priority queue."*
   - Right-side card switches to **Alert #33**, badge **FALSE POSITIVE**, and shows closed at
     simulated minute **30**.

**Expected final header:**
`35 alerts · 32 open in PQ · 1 investigating · 2 closed (1 false positive) · simulated clock 30 min`.

**History stack (top first), 4 entries:**
```
[0] Alert marked false positive | #33 | Open -> False Positive | t=30
[1] Alert resolved               | #14 | Investigating -> Resolved | t=15
[2] Alert investigated           | #1  | Open -> Investigating | t=0
[3] Alert investigated           | #14 | Open -> Investigating | t=0
```

**Say:** *"This is the alert workflow: a min-heap always gives the worst open alert first, a
circular ring shares work across analysts, status changes push onto a stack so Undo can reverse
them, and closing an alert advances the simulated clock by 15 minutes. #14 is resolved, #1 is
being investigated, and #33 is closed as a false positive."*

---

## 6. Investigation - prove the false positive and build the report

### 6a. IP Activity (hash table) - default view
The page opens with `203.0.113.66` already searched. Point out:
- `48 indexed events · 16 alerts linked · suspicious source: YES · trie prefix match: yes`.
- On the right, **Alerts linked to this IP (16)** includes #1 Investigating and #14 Resolved.

**(optional)** Click quick pick `192.0.2.77` to show another suspicious source with 12 events
and 8 alerts.

### 6b. Prove #33 is benign
1. Replace the Source IP with `10.0.1.5` and click **Search IP (hash table)**.
2. **Expected summary:** `98 indexed events · 1 alerts linked · suspicious source: no · trie
   prefix match: no`.
3. In **Alerts linked to this IP (1)**, the single row is **#33 · High · R4 · False Positive**.

**Say:** *"Same source IP as the R4 alert. The hash index returns 98 events, the suspicious-
indicator trie says no match, and only one alert was ever raised for it. Its recent events are
four SQL accesses from admin-pc to db-server in a four-minute maintenance window on Day 7. That
is the evidence the alert detail alone did not show."*

### 6c. Trie & Paths
1. Click the **Trie & Paths** sub-tab.
2. Default prefix `10.0.1.` shows **7 observed IPs**.
3. Click quick prefix `198.51.100.`.
   - **Expected:** `Prefix '198.51.100.' matched 1 observed IP address(es)`, row
     `198.51.100.23 · events 50 · alerts 4 · indicator`.
4. Point at **Adjacency list & path trace** on the right: `ws-04 -> web-server` is already
   computed as `ws-04 -> edge-switch-2 -> db-server -> web-server (6 ms)`.

### 6d. Suspicious Timeline (AVL)
Click the **Suspicious Timeline (AVL)** sub-tab.
- **Expected:** `124 event(s)` - the 120 original suspicious/restricted-service events plus the
  4 new SQL maintenance events - returned by an in-order AVL range query over all distinct
  timestamps.

### 6e. Reports & Rankings
1. Click the **Reports & Rankings** sub-tab.
2. Point at **Device event volume (quick sort)**: `web-server 269`, `db-server 204`,
   `mail-server 200`, `backup-server 180` ...
3. In **Incident investigation report**, keep `203.0.113.66` and click **Generate report**.
   - Preview starts with `Suspicious match : yes`, `Indexed events : 48`, `Alerts linked : 16`.
4. Change the report IP to `10.0.1.5` and click **Generate report**.
   - Preview now shows `Suspicious match : no`, `Indexed events : 98`, `Alerts linked : 1`, and
     under linked alerts: `#33 | High | R4 Restricted service access | status False Positive |
     event 1201 at D7 09:00`.
   - Button becomes **Download incident_10.0.1.5.txt** (clicking it is optional).

**Say:** *"The report is generated from the hash table and the AVL-ordered event history, and it
records the false-positive decision with the evidence."*

---

## 7. Analytics - the week in aggregate

**Do:** Let the page render. Optionally click **Write weekly report** (downloads
`report_weekly.txt`), or pick Day 7 and **Write daily report**.

**Expected:**
- **Total events:** 1,204
- **Total alerts:** 35 (204 suppressed as duplicates)
- **High-risk alerts:** 30 (1 Critical, 29 High, 3 Medium, 2 Low)
- **Avg resolution:** 22 min (average of the 15-minute and 30-minute closures, truncated;
  simulated clock 30 min)
- **Alerts by rule:** R1 17, R2 2, R3 1, R4 10, R5 3, R6 2
- **Top alert-generating IPs (max heap):** `203.0.113.66` 16, `192.0.2.77` 8, `10.0.1.13` 6,
  `198.51.100.23` 4, `10.0.1.5` 1
- **Device event volume** card subtitle: `32 Open · 1 Investigating · 1 Resolved · 1 False Positive`

**Say:** *"Everything on this page is computed from the same in-memory structures: hourly buckets,
daily counts, a max-heap ranking of source IPs, and quick-sorted device volumes. The new
maintenance source appears as one low-volume alert source, exactly as expected."*

---

## 8. Dry run - see the data structures move

**Do:**
1. In **Structure library**, click **Min-heap / priority queue** (or **AVL tree** if you prefer
   rotations).
2. Click **2x** for a faster playback.
3. Click **Auto run**.
4. Let it play for 10-15 seconds, then point at the **How it works** and **Step log** cards.
   The log is clickable to jump to any step; **Step back**, **Step**, **Reset** and **End** work
   while paused.

**Say:** *"This is the teaching layer: the same structures used by the pipeline are replayed with
plain-language steps. The step log can jump straight to the interesting operation, and Reset
replays it from the start."*

**(optional)** Click another module after Reset to show a second structure. The full library is:
Hash table, Min-heap / priority queue, Queue (FIFO + circular), Stack, Graph BFS, AVL tree, Trie,
Merge sort, Quick sort, Insertion sort.

---

## 9. System - persistence and runtime diagnostics

**Do:** Click **Save state**.

**Expected:**
- Banner: `SAVE OK - sentinel-grid-state.json downloaded (the six text files in one bundle).`
- Session action log records the save.
- The table lists the six in-memory files (`devices.txt`, `edges.txt`, `events.txt`,
  `rules.txt`, `blacklist.txt`, `alerts.txt`), each with its size and a **Download** button.

**Runtime diagnostics should match this final state:**
```
Topology           16 / 16 devices online
Links              18 (0 cut)
Event array        1204 / 1500 slots
FIFO queue         0 pending
Hash table         22 entries · 19 / 101 buckets · longest chain 2
AVL time index     1071 nodes · height 10 · root D4 04:41
Observed-IP trie   22 keys · 75 nodes
Suspicious trie    3 keys · 32 nodes
Alerts             35 total · 32 in priority queue · 204 suppressed
Analysts           5 in circular ring (5 slots)
History stack      4 entries
Simulated clock    30 min (simNow)
```

**Say:** *"Six plain-text files fully describe the simulation - topology, events, rules,
indicators and alerts. Saving bundles them into one JSON file so the session can be restored
later; all state lives in memory and every number is generated locally from the seed."*

### Optional persistence finale (only if you have an extra minute)
1. Click **Save state** (you already have the bundle in Downloads).
2. Click **Reset all state** - diagnostics show 0 events, 0 alerts, empty indexes.
3. Click **Load state** and choose the downloaded `sentinel-grid-state.json`.
   - Banner: `LOAD OK - Loaded saved state from text files (16 devices, 1204 events, 35 alerts).`
   - Diagnostics return to 1,204 events, 35 alerts, 32 in PQ, clock 30, average 22.
   - Note: by design, the history stack is a session action log and is cleared by a load (it
     becomes 0 entries); alert statuses, clock and suppressed count are restored.

---

## Closing line

*"That is Sentinel Grid end to end: topology, event indexing, rule-based detection, alert
workflow, investigation, analytics, visual dry runs, and persistence - every structure
hand-written and doing a real job, all in the browser with simulated data only."*

## Reset for the next run

The cleanest reset is simply a **hard refresh** of the browser tab - the preload restores the
default 1,200 events and 34 open alerts immediately. Do not rely on **Reset all state** alone
for the next run: it clears the pipeline, so you would need to refresh (or regenerate) before
starting this script again.
