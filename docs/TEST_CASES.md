# Sentinel Grid — Test Cases and Actual Results

> **Note:** this document was written for the Phase 1 console build. The verbose-trace option and the Qt desktop GUI it mentions have since been removed; the Phase 2 web GUI lives in `vite-app/`.


**Build tested:** `g++ -std=c++17 -Wall -Wextra structures.cpp monitor.cpp main_console.cpp -o cyber_monitor.exe`
**Result:** builds cleanly with 0 errors and 0 warnings (g++ 16.2, MSYS2 UCRT64, Windows).
**Method:** each case was executed against the compiled console program with scripted stdin lines
(one menu choice or prompted value per line). The "Actual result" column quotes the observed
output. Data are deterministic (fixed topology, RNG seed `20261223u`), so runs are repeatable.

---

## 1. Build and general robustness

| ID | Test case | Input / steps | Expected | Actual result | Status |
|---|---|---|---|---|---|
| T-B01 | Clean build with warnings enabled | `g++ -std=c++17 -Wall -Wextra structures.cpp monitor.cpp main_console.cpp -o cyber_monitor.exe` | No errors, no warnings | Build succeeded with no diagnostics | Pass |
| T-B02 | Invalid numeric menu input | Main: `abc`, then `99`, then `0` | Re-prompt on non-number; reject out-of-range option; exit cleanly | `Invalid number, try again.` → `Invalid option.` → `Goodbye.` | Pass |
| T-B03 | Empty-state operations | Main 3→7 (run detection with no events); 4→2 (peek PQ); 4→6 (status update); 6→1 (top IPs); 0→0 | Friendly messages, no crash | `No events yet. Generate events first.` / `Priority queue is empty.` / `No alerts. Run detection first.` / `No alerts yet. Run detection first.` | Pass |
| T-B04 | Duplicate device rejection | Topology 1→3: add `test-router` `10.0.9.1` type 1, then add `test-router` `10.0.9.2` type 1 | First succeeds, duplicate rejected | `Added test-router as Router.` then `Could not add device (duplicate ID/IP, empty field, or table full).` | Pass |
| T-B05 | Invalid device type | Topology 1→3 with type `9` | Rejected | `Invalid device type.` | Pass |
| T-B06 | Missing link/device | Topology 1→5 unknown link; 1→4 unknown device | Not found messages | `Link not found.` / `Device not found.` | Pass |
| T-B07 | Verbose trace toggle | System 7→4 (ON); Topology 1→9 BFS from `core-router` | With verbose ON, trace lines print; OFF is silent | `Verbose trace output is now ON.` followed by `[graph.bfs] discover core-router (0, 0)`, `[graph.bfs] visit core-router (0, 0)`, … | Pass |

---

## 2. Module 1 — Network topology

| ID | Test case | Input / steps | Expected | Actual result | Status |
|---|---|---|---|---|---|
| T1-01 | Default topology loaded | Start program, show devices/links | 16 devices, 18 links, all online/active | Startup message `Default topology loaded: 16 devices.`; device and link tables list 16 and 18 entries | Pass |
| T1-02 | Add device and link | Topology 1→3 add `test-router` `10.0.9.1` type 1; 1→5 add link `core-router`–`test-router` latency 2 | Device and link added | `Added test-router as Router.` then `Link added.` | Pass |
| T1-03 | Default shortest path | Topology 1→11 Dijkstra `ws-04` → `web-server` | Shortest path 6 ms | `Shortest path (6 ms): ws-04 -> edge-switch-2 -> db-server -> web-server` | Pass |
| T1-04 | Prim on connected graph | Topology 1→12 Prim from `core-router` (after adding `test-router` and link) | Spanning tree of all online devices | `Total tree latency: 30 ms (16 links)` (17 online devices, 16 edges) | Pass |
| T1-05 | Device failure removes node from reachability | Topology 1→7 fail `dns-server`; 1→13 connectivity from `core-router` | `dns-server` offline and disconnected | `dns-server is now OFFLINE (simulated failure).`; `Connected to core-router (16): …`; `Disconnected from core-router: dns-server (offline),` | Pass |
| T1-06 | Link cut reroutes traffic | Topology 1→8 cut `db-server`–`web-server`; 1→11 `ws-04` → `web-server`; restore link | Path avoids cut link | `Link cut.` → `Shortest path (8 ms): ws-04 -> edge-switch-2 -> core-router -> edge-switch-1 -> web-server` → `Link restored.` | Pass |
| T1-07 | Remove link and device | Topology 1→6 remove `core-router`–`test-router`; 1→4 remove `test-router` | Link and device removed | `Link removed.` / `Device and its links removed.` | Pass |
| T1-08 | Core-router failure disconnects network | Topology 1→7 fail `core-router`; 1→12 Prim from `edge-switch-1`; 1→9 BFS from `ws-01`; 1→13 connectivity from `core-router` | Prim covers only start component; BFS shows unreachable online devices | `Network is disconnected: tree covers 13 of 15 online devices. Total shown: 19 ms`; BFS visits 13 devices and reports `2 online device(s) not reachable from ws-01.`; connectivity reports `Connected to core-router (0): none` | Pass |
| T1-09 | Prim after one device failure | Fail `dns-server`, then run Prim from `core-router` | Remaining 15 online devices form a tree with 14 links | `Total tree latency: 25 ms (14 links)` (dns-server excluded) | Pass |
| T1-10 | Offline source traversal | With `core-router` offline, BFS/Dijkstra from it | No traversal | `Source device is offline; nothing reachable.` / `Source device is offline.` | Pass |

---

## 3. Module 2 — Events, queue, hash table, AVL tree, searches and sorts

| ID | Test case | Input / steps | Expected | Actual result | Status |
|---|---|---|---|---|---|
| T2-01 | Generate 1,200 events | Events 2→1 | 1,200 deterministic events generated and queued | `Generated 1200 simulated events.` | Pass |
| T2-02 | Process FIFO queue | Events 2→2 | 1,200 events indexed into hash table, AVL, observed-IP trie | `Processed 1200 queued events into the hash table and AVL time index.` | Pass |
| T2-03 | Hash table statistics | Events 2→10 | 22 distinct IP entries; collision chains shown; max chain small | `Hash table: 101 buckets, 22 IP entries, 19 buckets used, longest chain 2`; bucket lines list each IP with event counts | Pass |
| T2-04 | AVL structural summary | Events 2→11 | Balanced tree over distinct timestamps | `AVL nodes (distinct timestamps): 1068`, `AVL height: 10 (a leaf has height 0)`, `Root timestamp: D4 04:41, balance factor: -1` | Pass |
| T2-05 | Event summary counts | Events 2→4 | Totals by type and severity | `Total events: 1200`; types: `login_failed 205`, `login_success 220`, `connection 421`, `service_access 201`, `file_access 153`; severity: Low 792, Medium 396, High 12, Critical 0 | Pass |
| T2-06 | Hash search for attacker IP | Events 2→6, IP `203.0.113.66`, stop pagination with `q` | 48 events found chronologically | `Activity for 203.0.113.66 (alerts linked: 0) (48 events)`, first rows start at `D2 02:00` with IDs 1083, 1089, 1081, … | Pass |
| T2-07 | Binary-search time filter | Events 2→7: D2 02:00 to D2 02:59, then `q` | Burst events plus any baseline event in that hour | `Events from D2 02:00 to D2 02:59 (51 events)` | Pass |
| T2-08 | Linear search by ID | Events 2→5, ID `1083` | Event found at non-ID array position | `Found at array position 209:` followed by row for event 1083 (`D2 02:00 login_failed Medium 203.0.113.66 10.0.2.10 external web-server`) | Pass |
| T2-09 | Delete one event from duplicate-timestamp group | Events 2→12, ID `1083` | Only that event removed; AVL node stays because other events share D2 02:00 | `Removed event 1083 from AVL node D2 02:00 (the node stays if other events share that timestamp).` | Pass |
| T2-10 | AVL window reflects deletion | Events 2→13: D2 02:00 to D2 02:59, then `q` | 50 events (51 minus deleted 1083) | `AVL in-order events from D2 02:00 to D2 02:59 (50 events)` | Pass |
| T2-11 | Filter by event type | Events 2→8, type `1` (`login_failed`), `q` | 205 events, matching summary | `Events of type login_failed (205 events)` | Pass |
| T2-12 | Filter by severity | Events 2→9, severity `2` (Medium), `q` | 396 events, matching summary | `Events with severity Medium (396 events)` | Pass |
| T2-13 | Invalid event ID | Events 2→5, ID `99999` | Not found message | `No event with ID 99999.` | Pass |
| T2-14 | Regenerate resets indexes | Generate and process, then generate again and process again | Queue/hash/AVL/trie reset and 1,200 events queued again | `Generated 1200 simulated events.`; `Processed 1200 queued events into the hash table and AVL time index.`; AVL again shows 1068 nodes; an extra process attempt reports `Incoming queue is empty; all events are already indexed.` | Pass |

---

## 4. Module 3 — Suspicious activity detection

Test setup for the default run: Events 2→1, 2→2, back, then Detection 3→7.

| ID | Test case | Input / steps | Expected | Actual result | Status |
|---|---|---|---|---|---|
| T3-01 | Default rule list | Detection 3→1 | 6 rules with thresholds and duplicate interval 5 | R1 High, R2 High (8 events / 10 min), R3 Critical (25 / 10), R4 High, R5 Medium, R6 Low (30 / 30), interval `5 minutes` | Pass |
| T3-02 | Default detection totals | Run detection 3→7 | Alerts raised from planted patterns, duplicates suppressed | `Alerts created: 34, duplicates suppressed: 201` | Pass |
| T3-03 | Default alert severity distribution | Same run | Severity counts sum to 34 | `Low 2, Medium 3, High 28, Critical 1` | Pass |
| T3-04 | Default alert rule distribution | Same run | Rule counts sum to 34 | `R1 17, R2 2, R3 1, R4 9, R5 3, R6 2` | Pass |
| T3-05 | Add suspicious indicator | Detection 3→3, `10.9.9.9` | Indicator added to list and trie | `Indicator added to the suspicious trie.`; `Trie keys: 4, trie nodes: 39` | Pass |
| T3-06 | Duplicate/invalid indicator | Detection 3→3, `10.9.9.9` again | Rejected | `Could not add indicator (duplicate, invalid character, or list full).` | Pass |
| T3-07 | Remove suspicious indicator | Detection 3→4, `10.9.9.9` | Indicator removed and trie nodes pruned | `Indicator removed and trie pruned.`; `Trie keys: 3, trie nodes: 32` | Pass |
| T3-08 | Configure rule threshold/window | Detection 3→5: rule 3, option 2, threshold 10, window 10 | R3 updated | `Updated: 10 events in 10 minutes.` | Pass |
| T3-09 | Configure duplicate interval | Detection 3→6, interval 2 | Interval updated | `Duplicate alerts from the same rule and IP within 2 minute(s) are suppressed.` | Pass |
| T3-10 | Detection with changed parameters | Run detection after T3-08 and T3-09 | Different counts from defaults | `Alerts created: 52, duplicates suppressed: 198`; `Low 4, Medium 4, High 41, Critical 3`; rules R1 24, R2 4, R3 3, R4 13, R5 4, R6 4 | Pass |
| T3-11 | Restore default rules/indicators | Detection 3→8 | Defaults restored, alerts cleared | `Default rules, indicators and analyst ring restored; alerts cleared.` | Pass |
| T3-12 | Run detection with no events | Fresh program, Detection 3→7 | No crash; prompt to generate events | `No events yet. Generate events first.` | Pass |

---

## 5. Module 4 — Alerts, priority queue, analyst ring, history stack

Setup: generate + process + default detection. Alert IDs are assigned in event order; #14 is the
planted Critical connection flood, #1 is the first High suspicious-IP alert from `203.0.113.66`.

| ID | Test case | Input / steps | Expected | Actual result | Status |
|---|---|---|---|---|---|
| T4-01 | Priority queue top before processing | Alerts 4→2 (peek) | Critical alert first | `14 Critical R3 Connection flood 198.51.100.23 1160 D4 14:04 Open unassigned` | Pass |
| T4-02 | Process top alert | Alerts 4→3 | Pops #14, assigns first analyst, status Investigating | `14 Critical R3 Connection flood … Investigating Ayesha Khan`; `Simulated analyst: Ayesha Khan \| priority queue now holds 33 open alert(s).` | Pass |
| T4-03 | Process next alert (round-robin) | Alerts 4→3 again | Next priority alert (#1 High) assigned to next analyst | `Simulated analyst: Bilal Ahmed \| priority queue now holds 32 open alert(s).` | Pass |
| T4-04 | Undo last action | Alerts 4→7 | #1 restored to Open/unassigned; history entry removed | `Last alert action undone (status and analyst restored).` | Pass |
| T4-05 | Priority queue after undo | Alerts 4→2 | #1 back at queue top | `1 High R1 Suspicious IP indicator 203.0.113.66 1083 D2 02:00 Open unassigned` | Pass |
| T4-06 | History stack content after undo | Alerts 4→8 | Only #14 investigation remains | `Investigation history stack (1 entries, top first):` / `[0] Alert investigated \| alert #14 \| Open -> Investigating \| analyst unassigned -> Ayesha Khan` | Pass |
| T4-07 | Process #1 again | Alerts 4→3 | Analyst assignment continues round-robin at Sara Iqbal | `Simulated analyst: Sara Iqbal \| priority queue now holds 32 open alert(s).` | Pass |
| T4-08 | Resolve #1 | Alerts 4→6, ID 1, status 2 | `simNow` advances 15; resolvedTime 15; history pushed | `Alert 1 is now Resolved at simulated minute 15. History entry pushed on the investigation stack.` | Pass |
| T4-09 | Resolve Critical #14 | Alerts 4→6, ID 14, status 2 | Closed at simulated minute 30 | `Alert 14 is now Resolved at simulated minute 30. History entry pushed on the investigation stack.` | Pass |
| T4-10 | Mark #2 False Positive | Alerts 4→6, ID 2, status 3 | Closed at simulated minute 45 | `Alert 2 is now False Positive at simulated minute 45. History entry pushed on the investigation stack.` | Pass |
| T4-11 | Resolve #5 (Low) | Alerts 4→6, ID 5, status 2 | Closed at simulated minute 60 | `Alert 5 is now Resolved at simulated minute 60. History entry pushed on the investigation stack.` | Pass |
| T4-12 | History stack after six actions | Alerts 4→8 | 6 entries, newest first | `Investigation history stack (6 entries, top first):` with entries at simulated times 0, 0, 15, 30, 45, 60 | Pass |
| T4-13 | Escalation list | Alerts 4→9 | Unresolved alerts listed; High/Critical unresolved produce notifications | `30 unresolved alert(s), 26 simulated escalation notification(s).` with `>>> ESCALATION NOTIFICATION: alert #… [High] … is unresolved …` lines | Pass |
| T4-14 | Average resolution time after closures | Analytics 6→6 | (15 + 30 + 45 + 60) / 4 = 37.5 → integer 37 simulated minutes | `Average alert resolution time: 37 simulated minutes …` | Pass |
| T4-15 | Same status update rejected | Alerts 4→6, alert 14, status 2 again | No change | `Status was not changed.` | Pass |
| T4-16 | Undo on empty stack | Fresh run without any alert action, Alerts 4→7 | Nothing to undo | `Nothing to undo (history stack is empty).` | Pass |
| T4-17 | Invalid alert ID | Alerts 4→6, ID `999` | Not found | `Alert not found.` | Pass |
| T4-18 | Full demo workflow | Main 8, Step 5 | Three processed alerts; #14 Resolved at 15; #1 False Positive at 30; history depth 5; average 22 (truncated 22.5) | `Investigation history stack depth: 5. Next priority alert: #3 [High]`; Step 8 average `22 simulated minutes` | Pass |

---

## 6. Module 5 — Investigation

Setup: generate + process + default detection (demo state). Menu inputs in brackets.

| ID | Test case | Input / steps | Expected | Actual result | Status |
|---|---|---|---|---|---|
| T5-01 | Search IP activity via hash | Investigation 5→1, `203.0.113.66`, `q` | 48 events and 16 linked alerts | `Activity for 203.0.113.66 (alerts linked: 16) (48 events)`, first page from D2 02:00 | Pass |
| T5-02 | Prefix search via observed-IP trie | Investigation 5→2, `10.0.1.` | Lists 7 workstation/admin IPs with event and alert counts | `Prefix '10.0.1.' matched 7 IP address(es) in the trie:` followed by `10.0.1.11` … `10.0.1.5` style entries | Pass |
| T5-03 | Device neighbors via adjacency list | Investigation 5→3, `ws-04` | Linked device(s) and involvement count | `Devices linked to ws-04 (adjacency list): edge-switch-2 Switch 10.0.0.3 1 ms link UP, neighbor ONLINE`; `Events where this device is source or destination: 112` | Pass |
| T5-04 | Path trace between devices | Investigation 5→4, `ws-04`, `web-server` | Shortest path 6 ms | `Path: ws-04 -> edge-switch-2 -> db-server -> web-server (6 ms)` | Pass |
| T5-05 | Suspicious timeline from AVL | Investigation 5→5, `q` | All suspicious/restricted events in time order (120) | `Chronological suspicious events (AVL in-order) (120 events)`; first rows D2 02:00 `login_failed` from 203.0.113.66 | Pass |
| T5-06 | Device volume ranking | Investigation 5→6 | 16 devices ranked descending | `web-server 269`, `db-server 200`, `mail-server 200`, `backup-server 180`, `file-server 177`, `dns-server 174`, … switches/routers 0 | Pass |
| T5-07 | Incident report generation | Investigation 5→7, `203.0.113.66` | File written with alert and event history | `Incident report saved to incident_203.0.113.66.txt (48 events, 16 alerts linked).` File header: `Indexed events: 48`, `Alerts linked: 16`, `First seen: D2 02:00`, `Last seen: D7 20:52`, 16 alert rows, chronological event rows | Pass |
| T5-08 | Unknown IP search | Investigation 5→1, `10.9.9.9` | No activity message | `No indexed activity for 10.9.9.9.` | Pass |
| T5-09 | Prefix with no matches | Investigation 5→2, `172.16.` | Zero matches | `No observed IP starts with '172.16.'.` | Pass |

---

## 7. Module 6 — Security analytics and reports

Setup for default analytics: generate + process + default detection (demo state).

| ID | Test case | Input / steps | Expected | Actual result | Status |
|---|---|---|---|---|---|
| T6-01 | Top alert-generating IPs (max heap) | Analytics 6→1 | Ranked list with 203.0.113.66 first | `1 203.0.113.66 16`, `2 192.0.2.77 8`, `3 10.0.1.13 6`, `4 198.51.100.23 4` (4 IPs with alerts) | Pass |
| T6-02 | Alerts by severity | Analytics 6→2 | Sums to 34 | `Low 2, Medium 3, High 28, Critical 1` | Pass |
| T6-03 | Alerts by rule | Analytics 6→3 | Sums to 34 | R1 17, R2 2, R3 1, R4 9, R5 3, R6 2 | Pass |
| T6-04 | Devices by event volume (quick sort) | Analytics 6→4 | Descending counts matching T5-06 | Same ordering as T5-06 (web-server 269 first) | Pass |
| T6-05 | Hourly activity histogram | Analytics 6→5 | 24 buckets summing to 1,200; planted spikes at 02:00 (90) and 14:00 (88) | `Hourly activity 0-23: 47 49 90 62 52 42 39 41 55 53 47 55 46 47 88 41 56 44 48 38 36 35 43 46` (sum 1,200) | Pass |
| T6-06 | Average resolution with no closed alerts | Analytics 6→6 immediately after detection | No closed alerts message | `No Resolved or False Positive alerts yet.` | Pass |
| T6-07 | Alerts sorted by severity (insertion sort) | Alerts 4→5 (or Analytics 6→7) | Critical first, then High ordered by time/ID, then Medium, then Low | Output starts with `14 Critical R3 Connection flood …`, followed by High alerts in chronological/ID order, then Low alerts (#5, #15) | Pass |
| T6-08 | Daily report (Day 2) | Analytics 6→8, day 2 | File written with Day 2 breakdown | `Daily security report for day 2 saved to report_daily_D2.txt`; file shows `Window: D2 00:00 to D2 23:59`, `Events: 218` (login_failed 77, login_success 41, connection 50, service_access 23, file_access 27), `Alerts raised with event time on this day: 6`, plus global severity/rule totals and `Duplicate alerts suppressed … 201` | Pass |
| T6-09 | Invalid day for daily report | Analytics 6→8, day `9` | Rejected | `Invalid day.` | Pass |
| T6-10 | Weekly report | Analytics 6→9 | File written with full summary | `Weekly security report saved to report_weekly.txt`; contains totals (16 devices, 1200 events, 34 alerts, 201 suppressed), severity/rule/status counts, average resolution, top IPs, device volumes, hourly lines 00:00–23:00 | Pass |
| T6-11 | Average resolution after custom workflow | Analytics 6→6 after T4-08…T4-11 | Average of 15, 30, 45, 60 | `37 simulated minutes` (integer division of 37.5) | Pass |
| T6-12 | Full demo analytics | Main 8, Step 8 | Reports and save generated | Top IPs, device volumes, average `22 simulated minutes`, hourly summary, `incident_203.0.113.66.txt`, `report_weekly.txt`, and save files written | Pass |

---

## 8. Persistence and full demonstration

| ID | Test case | Input / steps | Expected | Actual result | Status |
|---|---|---|---|---|---|
| T8-01 | Save all data | After detection/workflow: System 7→1 | Six text files written | `Saved devices.txt, edges.txt, events.txt, rules.txt, blacklist.txt, alerts.txt` | Pass |
| T8-02 | Load saved data | System 7→2 in same or new process | Topology, events, indexes, rules, alerts restored | `Loaded saved state from text files (16 devices, 1200 events, 34 alerts).` | Pass |
| T8-03 | Load preserves alert status and priority queue | Demo run (steps 4–5 done: #14 and #1 Investigating, #2 Investigating; #14 Resolved), then save; new process load; Alerts 4→1 and Analytics 6→6 | 34 alerts; 31 Open in PQ (34 minus #14, #1, #2); average resolution 15 for closed #14 | `Alerts: 34, suppressed duplicates: 201`, `Priority queue holds 31 open alert(s).`, average resolution `15 simulated minutes` | Pass |
| T8-04 | Processing after load assigns correctly | After T8-02, Alerts 4→3 | Top open alert processed, analyst ring re-initialized | `Processed highest-priority alert and assigned the next analyst:` with `Ayesha Khan` | Pass |
| T8-05 | Malformed save file | Replace `devices.txt` with `abc`, then System 7→2 | Graceful failure; program continues | `Load failed: devices.txt is malformed.` | Pass |
| T8-06 | Missing save files | Run System 7→2 in an empty directory | Graceful failure listing requirement | `Load failed: Missing save file(s). Save first (devices, edges, events, rules, blacklist, alerts).` | Pass |
| T8-07 | Full demonstration end-to-end | Main 8 then 0 | All 8 steps complete without error | Steps 1–8 printed expected values: 1200 processed; 6 ms path; cut reroute 8 ms; 34 alerts/201 suppressed; PQ top #14; analysts Ayesha/Bilal/Sara; history depth 5; IP 48 events/16 alerts; prefix 1 match; 120 timeline events; top IPs; busiest devices; average 22; incident and weekly reports; state saved; `FULL DEMONSTRATION COMPLETE` | Pass |

**Note on T8-03:** The save/load test sequence processed #14 (Ayesha Khan), processed #1 (Bilal
Ahmed), then resolved #14 at simulated minute 15, saved, exited, and loaded the state in a new
process. Alert #1 remained Investigating, #2 and the remaining 31 alerts remained Open, so the
rebuilt priority queue held 31 alerts and the only closed alert was #14 (15 − 0 = 15 minutes).
The demo separately exercises False Positive closure and undo.

---

## 9. Determinism and coverage checklist

- Two separate runs produce identical event summary counts, alert totals (34), suppression count
  (201), top IPs, hourly histogram, and resolution times.
- Every required structure was exercised through the UI: adjacency list (BFS/DFS/Dijkstra/Prim),
  hash table with chains, AVL with duplicate timestamps and deletion, observed-IP trie and
  suspicious-indicator trie, alert min-heap, max heap, linked queue, circular analyst queue,
  history stack, merge/quick/insertion sorts, linear/binary/hash/trie searches, and save/load.
- Edge conditions tested: empty structures, duplicates, invalid menu choices, unknown IDs/IPs,
  out-of-range days, malformed and missing files, disconnected graph, offline source,
  same-status update, undo on empty stack.
