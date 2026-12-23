# Sentinel Grid — User Manual (Phase 1 Console)

> **Note:** this document was written for the Phase 1 console build. The verbose-trace option and the Qt desktop GUI it mentions have since been removed; the Phase 2 web GUI lives in `vite-app/`.


This manual explains every screen of the console program and walks through common analyst tasks.
The program uses only simulated data and never touches a real network.

---

## 1. Starting the program

```
g++ -std=c++17 -Wall -Wextra structures.cpp monitor.cpp main_console.cpp -o cyber_monitor.exe
.\cyber_monitor.exe
```

On startup the program loads the default 16-device topology and the default detection rules and
suspicious indicators. Nothing is generated or indexed yet: choose **2 → 1** and **2 → 2** to
create and process events (or run option **8** for the complete demonstration).

### Input conventions

- Enter one value per line and press Enter. Prompts end with `:`.
- Numeric menus re-prompt on non-numeric text with `Invalid number, try again.`; use `0` to go back.
- Long lists show 20 rows per page. At `-- more events -- Enter=next page, q=stop:` press Enter for
  the next page or type `q` to stop early.
- File names are fixed by the program; save files and reports are written to the **current working
  directory**.
- `D# HH:MM` means simulated Day `#`, hour, minute. The simulated week starts at `D1 00:00`.

---

## 2. Main menu

| Option | Area | What it does |
|---|---|---|
| 1 | Network topology | Manage devices/links, simulate failures and link cuts, run BFS, DFS, Dijkstra, Prim |
| 2 | Events and indexes | Generate events, process the queue, view/search/filter events, inspect hash table and AVL tree |
| 3 | Suspicious activity detection | View and edit rules, thresholds, indicators, duplicate interval; run detection |
| 4 | Alert management | Peek/process the priority queue, update statuses, undo, view history, escalation list |
| 5 | Network investigation | IP activity, prefix search, neighbors, path trace, suspicious timeline, incident report |
| 6 | Security analytics | Top IPs, counts, device volume ranking, hourly activity, resolution time, reports |
| 7 | System | Save/load all data, reload default topology, verbose trace toggle, restore defaults |
| 8 | Run full demonstration | Scripted 8-step tour of the entire system with fresh data |
| 0 | Exit | Frees memory and exits |

---

## 3. Network Topology (Module 1)

| Option | Action | Prompts |
|---|---|---|
| 1 | Display devices | — (index, ID, type, IP, ONLINE/OFFLINE, link count) |
| 2 | Display links | — (device A, device B, latency, UP/CUT) |
| 3 | Add device | Device ID, IP address, type (`1` Router, `2` Switch, `3` Workstation, `4` Server) |
| 4 | Remove device | Device ID (also removes its links) |
| 5 | Add link | First device ID, second device ID, latency in ms (> 0) |
| 6 | Remove link | First device ID, second device ID |
| 7 | Simulate device failure / restore | Device ID (toggles ONLINE/OFFLINE) |
| 8 | Simulate link cut / restore | First ID, second ID, `1` cut or `2` restore |
| 9 | BFS traversal | Source device ID → visit order, hop counts, unreachable online count |
| 10 | DFS traversal | Source device ID → recursive preorder, unreachable online count |
| 11 | Dijkstra shortest path | Source ID, destination ID → distance table and shortest path |
| 12 | Prim minimum spanning tree | Start device ID → chosen links; warns if the graph is disconnected |
| 13 | Connected / disconnected devices | Root device ID → list of reachable and unreachable devices |

Notes:

- Duplicate device IDs/IPs, blank fields, self-links, duplicate links, latency ≤ 0, and a full
  table (20 devices) are rejected with a message.
- Offline devices and cut links are ignored by all traversals and shortest paths.
- Example: after `8` cut `db-server` / `web-server`, `11` from `ws-04` to `web-server` reports
  `ws-04 -> edge-switch-2 -> core-router -> edge-switch-1 -> web-server (8 ms)` instead of the
  normal 6 ms path through `db-server`.
- If the start device of Prim is in a smaller component (for example `core-router` failed), Prim
  prints the tree of that component and `Network is disconnected: tree covers X of Y online
  devices.`

---

## 4. Events and Indexes (Module 2)

| Option | Action | Prompts / output |
|---|---|---|
| 1 | Generate 1,200 simulated events | Resets all indexes/alerts, creates deterministic events, queues them |
| 2 | Process incoming event queue | Indexes every queued event into hash table, AVL tree, observed-IP trie |
| 3 | List events (chronological) | Paginated event table |
| 4 | Event summary | Totals by type and severity |
| 5 | Search event by ID (linear search) | Event ID → array position and event row |
| 6 | Search all activity for an IP (hash table) | IP → chronological paginated events |
| 7 | Filter by time window (binary search + scan) | Start day/hour, end day/hour → matching events |
| 8 | Filter by event type | Type number (`1` login_failed … `5` file_access) |
| 9 | Filter by severity | Severity number (`1` Low … `4` Critical) |
| 10 | Show hash table / collision chains | Bucket number, IP entries, event counts per IP |
| 11 | AVL time-index summary | Distinct timestamps, height, root timestamp and balance factor |
| 12 | Remove an event from the AVL time index | Event ID (only removes from AVL, not from the event array) |
| 13 | Events in a time window via AVL (in-order) | Start day/hour, end day/hour → events via the AVL range query |

Tips:

- Always **1 → 2** before searching or running detection. Option 6 without indexing prints a
  reminder to process the queue.
- Events are numbered when created, then sorted by `(time, id)`; the linear search handles IDs that
  are not in array order.
- After removing an event with option 12, option 13 shows one fewer event in that window while
  option 7 (array scan) still shows it — a useful demonstration that the AVL index was updated.

---

## 5. Suspicious Activity Detection (Module 3)

| Option | Action | Details |
|---|---|---|
| 1 | Show rules and thresholds | Six rules with severity, enabled flag, description, threshold/window, duplicate interval |
| 2 | Show suspicious IP / prefix indicators | Lists indicators and trie key/node counts |
| 3 | Add suspicious indicator | IP or prefix using digits, `.` or `:`; duplicates rejected |
| 4 | Remove suspicious indicator | Removes from list and prunes the suspicious trie |
| 5 | Configure a rule | Rule number 1–6; then `1` toggle enabled or `2` change threshold and window |
| 6 | Configure duplicate suppression interval | Minutes `0`–`1440` |
| 7 | Run detection on all indexed events | Evaluates enabled rules and prints totals by severity and rule |
| 8 | Restore default rules and indicators | Resets rules, indicators, analyst ring, and clears alerts |

Default rules:

| Rule | Trigger | Default |
|---|---|---|
| R1 Suspicious IP indicator | Source IP begins with a stored suspicious IP/prefix | indicators: `203.0.113.66`, `198.51.100.`, `192.0.2.77` — High |
| R2 Repeated failed logins | `login_failed` events from one IP in window ≥ threshold | 8 in 10 min — High |
| R3 Connection flood | `connection` events from one IP in window ≥ threshold | 25 in 10 min — Critical |
| R4 Restricted service access | `service_access` with `telnet`, `rdp`, or `sql` | single event — High |
| R5 Unusual internal communication | Source device `ws-*` → `db-server` with `sql` | single event — Medium |
| R6 High event frequency | Any events from one IP in window ≥ threshold | 30 in 30 min — Low |

Duplicate suppression: when a rule produces an alert for a source IP and another alert from the
**same rule and IP** already exists within the configured interval (event time difference ≤
interval), the new alert is not created; `suppressed duplicates` is incremented instead.

Rules with a threshold (R2, R3, R6) can be tuned; R1, R4, R5 trigger on a single event and report
that they have no threshold/window to change.

Default run on fresh data produces **34 alerts** and suppresses **201 duplicates**
(Low 2, Medium 3, High 28, Critical 1; R1 17, R2 2, R3 1, R4 9, R5 3, R6 2).

---

## 6. Alert Management (Module 4)

| Option | Action | Notes |
|---|---|---|
| 1 | Alert summary | Status counts, severity counts, number of open alerts in the priority queue |
| 2 | Peek next alert in priority queue | Shows top of heap without changing it |
| 3 | Process next alert | Pops top Open alert, assigns next analyst round-robin, sets Investigating, pushes history |
| 4 | List all alerts | ID order |
| 5 | List alerts by severity | Insertion-sorted: severity high→low, then earlier time, then lower ID |
| 6 | Update alert status | Alert ID, then new status: `0` Open, `1` Investigating, `2` Resolved, `3` False Positive |
| 7 | Undo last alert action | Restores previous status, analyst, and resolved time from the history stack |
| 8 | Show investigation history stack | Top-first list of accepted actions |
| 9 | Unresolved alerts and escalation notifications | Lists Open/Investigating alerts; flags unresolved High/Critical alerts |

Priority order: **Critical > High > Medium > Low**; ties go to the earlier event time, then lower
alert ID. The five simulated analysts are assigned in a fixed round-robin:
Ayesha Khan → Bilal Ahmed → Sara Iqbal → Usman Tariq → Hina Raza → Ayesha Khan → …

Status rules:

- `Open`: not yet processed; present in the priority queue.
- `Investigating`: assigned to an analyst; removed from the open queue.
- `Resolved` / `False Positive`: closing the alert advances the simulated analyst clock by 15
  minutes and stores that clock value as `resolvedTime`.
- Reopening (`Open`) clears the analyst and resolved time and returns the alert to the queue.
- Updating to the current status is rejected with `Status was not changed.`

Undo restores only the most recent accepted action. Actions that can be undone include processing
an alert (status/analyst restored) and status updates (including closures: the stored resolved time
is restored and the simulated clock value is not rewound).

Example: with default data, option `2` shows alert **#14 [Critical] R3 Connection flood** from
`198.51.100.23`; option `3` moves it to Investigating with Ayesha Khan (33 open alerts left).

---

## 7. Network Investigation (Module 5)

| Option | Action | Example |
|---|---|---|
| 1 | Search all activity for an IP (hash table) | `203.0.113.66` → 48 events, 16 linked alerts |
| 2 | Search IP addresses by prefix (trie) | `10.0.1.` → 7 observed IPs with event/alert counts |
| 3 | Devices linked to a device (adjacency list) | `ws-04` → `edge-switch-2`, 1 ms link UP, 112 involved events |
| 4 | Trace communication path between two devices | Accepts device IDs or IPs; uses Dijkstra |
| 5 | Chronological suspicious events (AVL in-order) | 120 events in time order (suspicious sources or restricted services) |
| 6 | Compare event volume across devices (quick sort) | `web-server 269`, `db-server 200`, … |
| 7 | Generate incident investigation report | Enter IP → writes `incident_<safe-ip>.txt` |

The incident report contains the subject IP, whether the trie considers it suspicious, number of
indexed events, linked alert count, first/last seen time, every alert from that IP with status and
analyst, and the chronological event history.

---

## 8. Security Analytics (Module 6)

| Option | Action | Output / file |
|---|---|---|
| 1 | Top 10 alert-generating IPs (max heap) | Ranked IP + alert count |
| 2 | Alerts by severity | Counts for Low, Medium, High, Critical |
| 3 | Alerts by rule | Counts for R1–R6 |
| 4 | Devices by event volume (quick sort) | Ranked device list |
| 5 | Hourly network activity | 24 rows with proportional `#` bars |
| 6 | Average alert resolution time | Mean simulated minutes over closed alerts, or a message |
| 7 | Alerts sorted by severity (insertion sort) | Full alert table ordered by severity/time/ID |
| 8 | Daily security report | Enter day 1–7 → `report_daily_D<day>.txt` |
| 9 | Weekly security report | `report_weekly.txt` |

Report contents:

- **Daily:** day window, event count, events by type, events by severity, number of alerts whose
  event time falls on that day, global alert severity and rule totals, latest duplicate
  suppression count.
- **Weekly:** device/event/alert totals, suppressed count, alerts by severity/rule/status, average
  resolution time, top alert-generating IPs, device event volume, hourly activity.

The daily report's "Alerts by severity/rule" section is the overall alert summary (same as the
weekly report); use "Alerts raised with event time on this day" for the day-specific figure.

---

## 9. System Menu

| Option | Action |
|---|---|
| 1 | Save all data: `devices.txt`, `edges.txt`, `events.txt`, `rules.txt`, `blacklist.txt`, `alerts.txt` |
| 2 | Load all data from those six files (validates content; rebuilds indexes and priority queue) |
| 3 | Reload default network topology |
| 4 | Toggle verbose trace output (prints `[structure.operation] action label (index, value)` lines) |
| 5 | Restore default detection rules, indicators, analyst ring, and clear alerts |

Persistence notes:

- The topology (including offline devices and cut links), events, rules, duplicate interval,
  indicators, alerts, suppressed count, and simulated clock are saved.
- On load, the history stack is cleared and the analyst round-robin restarts at Ayesha Khan.
- Files must all be present and well formed; otherwise a specific error such as
  `Load failed: devices.txt is malformed.` or `Load failed: Missing save file(s)...` is shown and
  the load does not complete.

---

## 10. Full Demonstration

Main menu option **8** runs a self-contained scripted tour with freshly generated data:

1. Fresh topology (16 devices, 18 links), generate and process 1,200 events (hash/AVL/trie stats).
2. Shortest path `ws-04 → web-server` (6 ms).
3. Cut `db-server ↔ web-server`, reroute (8 ms), restore.
4. Run detection (34 alerts, 201 suppressed, severity totals, queue top #14 Critical).
5. Process the top three alerts in priority order (Ayesha, Bilal, Sara), resolve #14, mark #1 False
   Positive, show history depth 5 and the next priority alert.
6. Investigate `203.0.113.66` (48 events, 16 alerts) and prefix-search `198.51.100.`.
7. Print the first events of the 120-event suspicious timeline.
8. Run analytics, write the incident, weekly and save files.

The demo leaves the program with the demonstrated state loaded, so you can explore the Alert,
Investigation, and Analytics menus afterwards. Use **Events → 1** to start over with fresh data.

---

## 11. Suggested Workflows

### A. First look

1. `2` → `1` (generate) → `2` (process) → `11` (AVL summary) → `0`
2. `3` → `7` (run detection) → `0`
3. `4` → `2` (peek) → `3` (process) → `6` (update status) → `0`
4. `6` → `1` (top IPs) → `9` (weekly report) → `0`

### B. Simulate an outage and reroute

1. `1` → `11` `ws-04` `web-server` → note 6 ms path.
2. `1` → `8` cut `db-server` `web-server`.
3. `1` → `11` `ws-04` `web-server` → alternative 8 ms path.
4. `1` → `8` restore `db-server` `web-server`.

### C. Tune detection

1. `3` → `5` → rule `3` → option `2` → threshold `10`, window `10`.
2. `3` → `6` → interval `2`.
3. `3` → `7` → observe changed alert and suppression counts.
4. `3` → `8` restores defaults and clears alerts.

### D. Investigate a suspicious IP

1. `2` → `6` → `203.0.113.66` → browse events (`q` to stop).
2. `5` → `1` → `203.0.113.66` → browse activity.
3. `5` → `7` → `203.0.113.66` → open `incident_203.0.113.66.txt`.
4. `6` → `9` → review `report_weekly.txt`.

### E. Save and resume

1. `7` → `1` (save) → `0` (exit).
2. Start the program again → `7` → `2` (load) → check `4` → `1` and `6` → `6`.

---

## 12. Troubleshooting

| Message | Meaning / fix |
|---|---|
| `No events yet. Generate events first.` | Run Events `2` → `1` before detection |
| `No events indexed yet. Run 'Process incoming event queue' first.` | Run Events `2` → `2` after generating |
| `Incoming queue is empty; all events are already indexed.` | The queue was already processed |
| `No indexed activity for <ip>.` | That IP appears in no processed event |
| `Source device is offline; nothing reachable.` | Restore the device first (Topology `7`) |
| `No active path from <a> to <b>.` | A device is offline, a link is cut, or the graph is partitioned |
| `No alerts. Run detection first.` | Run Detection `3` → `7` |
| `No Open alerts in the priority queue.` | All alerts are Investigating/closed, or no alerts exist |
| `Nothing to undo (history stack is empty).` | No accepted alert action in this session (history is cleared on load/detection reset) |
| `Load failed: Missing save file(s)...` | Run System `1` (save) first; files live in the current working directory |
| `Load failed: <file> is malformed.` | A save file was edited or corrupted; restore it or save again from a fresh state |
| `Could not add device/link ...` | Duplicate, invalid field, bad latency, or table full |
| `Could not add indicator ...` | Duplicate, empty, invalid character (allowed: digits `.` `:`), or list full (30) |

Verbose trace: if you enable System `4`, expect many `[...]` lines during graph and structure
operations. Toggle it off the same way. With verbose off and no GUI sink installed, tracing is
silent and has negligible cost.

---

## 13. Data and Safety Notes

- All 16 devices, IP addresses, events, alerts, analysts, and reports are simulated. External IPs
  are documentation ranges (`192.0.2.x`, `198.51.100.x`, `203.0.113.x`).
- The simulator does not open sockets, read system logs, or scan any host.
- Deleting `*.txt` save/report files in the working directory resets persistence; the program
  regenerates everything from its built-in seed and defaults.
