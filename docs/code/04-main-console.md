> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

# Chapter 04 — The Console Front End

`main_console.cpp` is the Phase 1 user interface: input helpers, formatting helpers, one menu per
module, and the scripted full demonstration, ending in `main()`. It is a pure consumer of the core
API in `monitor.h`; no data structure is implemented here.

It is 1,315 lines; the chapter is written in two parts and merged into one gapless table. Line
numbers are 1-based and match the committed file.

## `main_console.cpp` — menus, validation, formatting, full demo (1315 lines)

The file follows a consistent pattern for every module: small `*Action()` functions do the real
work and print results, and a `*Menu()` function loops printing numbered options and dispatching
on a validated integer choice.

| Lines | Code | Explanation |
|---|---|---|
| 1–5 | `#include "monitor.h"` … `using namespace std;` | Includes the core contract, trace hook and `<iostream>` for console I/O. |
| 6–13 | `static string trim(const string &s) {` … `}` | Strips leading/trailing spaces, tabs and carriage returns. `\r` matters on Windows, where input lines may end with CRLF. Returns `""` if the string is all whitespace. |
| 14–29 | `static bool parseInt(const string &s, int &out) {` … `}` | Strict integer parser: optional sign, at least one digit, only digits after that, and a magnitude cap (10⁹) so overflow cannot wrap. Returns false on any invalid character, leaving `out` untouched. |
| 30–37 | `static bool readInt(const string &prompt, int &out) {` … `}` | Prints a prompt, reads one whole line (so leftover input never breaks the next prompt), parses it and reports an invalid number. Returns false on parse error or EOF. |
| 38–44 | `static int askInt(const string &prompt) {` … `}` | Re-prompts until a valid integer arrives. If input reaches EOF the loop would spin forever, which is why `readInt` returning false still lets the loop re-ask; the main menu handles EOF separately. |
| 45–51 | `static string readString(const string &prompt) {` … `}` | Reads one trimmed line, returning `""` on EOF. Used for ids, IPs and device names. |
| 52–57 | `// ---------------- formatting helpers ----------------` … | Section marker and `padRight`: pad to a width, or truncate when the text is already longer, which keeps table columns aligned even for long IPs or device ids. |
| 58–63 | `static string padLeft(int value, int width) {` … `}` | Right-aligns a number inside a field (used by the hourly histogram). |
| 64–67 | `static string two(int n) {` … `}` | Two-digit zero padding helper. |
| 68–73 | `static string formatTime(int minutes) {` … `}` | Minutes since Day 1 00:00 → `D# HH:MM`, mirroring the GUI formatter. |
| 74–81 | `// EVENT MENU (Module 2 grows here)` … `}` | Banner and `generateAction`: generate 1,200 events and print how many were created. |
| 82–113 | `static void listEvents() {` … `}` | Paginated event table (20 per page) with aligned columns; prompts between pages, accepting Enter for the next page or `q`/`Q` to stop. Handles the empty case.
| 114–136 | `static void eventSummary() {` … `}` | Counts events by type and severity with bounds checks, prints the totals and the simulated week window. |
| 137–144 | `static void printEventHeader() {` … `}` | Shared header + dashed separator so every event listing has identical columns. |
| 145–152 | `static void printEventLine(const Event &e) {` … `}` | Formats one event row with the same widths as the header. |
| 153–170 | `static void printIndexedEvents(const int idx[], int n, const string &title) {` … | Prints an arbitrary list of event indices (from hash, binary search, AVL range, …) as a paginated table, reusing the header/line helpers. This is the workhorse of Module 2's searches and filters. |
| 171–186 | `static bool askTimeWindow(int &start, int &end) {` … | Reads start/end day and hour, validates each field, converts to absolute minutes (`end` includes the whole hour, hence `+ 59`), and rejects a reversed window. Returns false without touching the caller's flow on invalid input. |
| 187–194 | `static void processQueueAction() {` … | Drains the FIFO queue into the indexes, with friendly messages for "no events" and "queue already empty". |
| 195–204 | `static void searchByIdAction() {` … | Linear search by id; on success prints the array position and the full event row. |
| 205–222 | `static void searchIpAction() {` … | Hash search by IP: copies the linked event indices (capped), reverses them to chronological order, and prints them with the linked alert count. |
| 223–235 | `static void filterTimeAction() {` … | Time-window filter using the two binary searches (`lowerBoundTime`/`upperBoundTime`) and then collecting the index range. |
| 236–247 | `static void filterTypeAction() {` … | Linear filter by event type; the menu numbers types 1–5 and subtracts one to get the enum.
| 248–259 | `static void filterSeverityAction() {` … | Linear filter by severity 1–4. |
| 260–279 | `static void hashStatsAction() {` … | Prints bucket count, entries, used buckets and longest chain, then every non-empty bucket with its chain (`ip (n events) -> ...`) so collisions are visible. |
| 280–291 | `static void avlSummaryAction() {` … | Prints node count (distinct timestamps), tree height, root timestamp and balance factor, plus a reminder that equal timestamps share a node. |
| 292–303 | `static void avlDeleteAction() {` … | Finds an event by id, then removes exactly that event from the AVL node for its timestamp, explaining that the node survives if other events share the minute. |
| 304–312 | `static void avlWindowAction() {` … | Reads a time window and prints it through `avlRange` (in-order, so chronological). |
| 313–352 | `static void eventMenu() {` … `}` | The Module 2 menu loop: 13 numbered actions plus back, dispatching to the functions above. `readInt` failure just reprints the menu. |
| 353–356 | `// TOPOLOGY MENU (Module 1)` | Section banner. |
| 357–370 | `static void showDevices() {` … `}` | Device table with index, id, type, IP, ONLINE/OFFLINE and degree (count of adjacency nodes). |
| 371–389 | `static void showLinks() {` … `}` | Link table; only `i < to` directions are printed so each undirected edge appears once, showing latency and UP/CUT. |
| 390–400 | `static void addDeviceAction() {` … `}` | Reads id/IP/type (1–4 mapped to 0–3) and reports the library's rejection reason generically when `addDevice` returns `-1`. |
| 401–406 | `static void removeDeviceAction() {` … | Removes by id and reports success or "not found". |
| 407–414 | `static void addLinkAction() {` … | Reads two ids and a latency; the library rejects unknown devices, duplicates, self-links and non-positive latency. |
| 415–421 | `static void removeLinkAction() {` … | Removes an undirected link by device ids. |
| 422–429 | `static void toggleDeviceAction() {` … | Flips a device's online flag to simulate failure/restore and prints the new state. |
| 430–438 | `static void toggleLinkAction() {` … | Reads two ids and an operation (1 cut, 2 restore), validates it and calls `setLinkActive`. |
| 439–454 | `static void bfsAction() {` … `}` | Runs BFS, prints the visit order and hop table, and warns how many online devices are unreachable from the source. The `count == 0` case means the source is offline. |
| 455–467 | `static void dfsAction() {` … `}` | Same for DFS (visit order only), with the same unreachable warning. |
| 468–486 | `static void dijkstraAction() {` … `}` | Runs Dijkstra from a source, prints every reached device's latency, and either shows the shortest path string to the destination or reports that no active path exists (`dist == -1`). |
| 487–509 | `static void primAction() {` … `}` | Builds the minimum spanning tree, prints each chosen edge with its weight and the total, and explicitly reports a disconnected online graph when fewer than `onlineDeviceCount() - 1` edges were chosen. |
| 510–532 | `static void connectivityAction() {` … `}` | Uses one BFS to partition devices into reachable and not reachable from a root, marking offline devices in the latter list. Demonstrates both sides of the graph's connectivity.
| 533–572 | `static void topologyMenu() {` … `}` | Module 1 menu: 13 actions covering display, mutation, failure simulation, traversals and connectivity. |
| 573–576 | `// DETECTION MENU (Module 3) AND ALERTS MENU (Module 4)` | Section banner. |
| 577–580 | `static string analystLabel(int idx) {` … | Analyst index → name with `unassigned` fallback (console-local copy of the GUI helper). |
| 581–585 | `static string ruleLabel(int ruleId) {` … | Rule id (1-based) → name with an unknown fallback. |
| 586–592 | `static void printAlertHeader() {` … | Alert table header: id, severity, rule, source IP, event, time, status, analyst. |
| 593–599 | `static void printAlertLine(const Alert &a) {` … | One formatted alert row. |
| 600–612 | `static void listRulesAction() {` … `}` | Shows every rule with severity, enabled flag, description and threshold/window when applicable, then the duplicate interval. |
| 613–620 | `static void showIndicatorsAction() {` … | Lists the suspicious indicator mirror plus trie key/node counts. |
| 621–626 | `static void addIndicatorAction() {` … | Adds an indicator and reports the shared rejection message. |
| 627–632 | `static void removeIndicatorAction() {` … | Removes an indicator (trie pruned) or reports it missing. |
| 633–661 | `static void configureRuleAction() {` … `}` | Lists rules, reads a rule number, then either toggles it, edits threshold/window (validated against `MAX_EVENTS` and `MINUTES_PER_WEEK`), or cancels. Rules with threshold 0 are single-event triggers and cannot be tuned. |
| 662–669 | `static void duplicateIntervalAction() {` … | Sets the duplicate-suppression interval with a 0–1440 validation. |
| 670–685 | `static void runDetectionAction() {` … | Runs detection, prints created/suppressed totals, severity counts and per-rule counts. |
| 686–718 | `static void detectionMenu() {` … `}` | Module 3 menu loop including "restore defaults" which calls `initDetection()`. |

| 719–733 | `static void alertsSummaryAction() {` … `}` | Status counts (bounds-checked), severity counts, suppressed duplicates and current priority-queue size. |
| 734–739 | `static void listAlertsByIdAction() {` … | Prints all alerts in array (id) order. |
| 740–748 | `static void listAlertsBySeverityAction() {` … | Uses the insertion-sort helper to print alerts in priority order, showing the sort's real output. |
| 749–756 | `static void peekAlertQueueAction() {` … | Shows the heap top without removing it. |
| 757–766 | `static void processNextAlertAction() {` … | Pops the most urgent Open alert, prints it with the assigned analyst and the new queue size. |
| 767–782 | `static void updateAlertStatusAction() {` … | Finds an alert by id, shows its status, reads a new one, validates it and calls `updateAlertStatus`, reporting the resolution minute when closed. |
| 783–787 | `static void undoAlertAction() {` … | Pops the history stack through `undoLastAlertAction`. |
| 788–797 | `static void showHistoryAction() {` … | Walks the history stack top-first, printing action, alert, status transition, analyst transition and time. |
| 798–825 | `static void escalationAction() {` … | Lists every unresolved alert, then emits simulated escalation notifications for unresolved High/Critical ones, noting whether each is assigned, and summarises the counts. |
| 826–857 | `static void alertsMenu() {` … `}` | Module 4 menu loop with nine actions. |
| 858–861 | `// INVESTIGATION MENU (Module 5) AND ANALYTICS MENU (Module 6)` | Section banner. |
| 862–866 | `static int findDeviceOrIp(const string &text) {` … | Accepts either a device id or an IP by trying the id search first and falling back to the IP search. Used by the path tracer. |
| 867–880 | `static void printPathTrace(const string &a, const string &b) {` … | Resolves both endpoints, runs Dijkstra from the source and prints either the shortest path with its latency or a clear "no active path"/"offline source" message. |
| 881–897 | `static void prefixSearchAction() {` … `}` | Trie prefix search over observed IPs; for each match it enriches the line with hash event and alert counts. Guards the empty trie and empty prefix. |
| 898–918 | `static void deviceNeighborsAction() {` … | Prints a device's adjacency list (neighbour id, type, IP, latency, link state, neighbour state) and how many events mention the device. |
| 919–927 | `static void compareDeviceVolumesAction() {` … | Prints the quick-sorted device volumes with ranks. |
| 928–940 | `static void incidentReportAction() {` … | Writes the incident report for an IP and prints the file name plus event/alert counts on success. |
| 941–979 | `static void investigationMenu() {` … `}` | Module 5 menu: hash activity, trie prefix search, neighbours, path trace, suspicious timeline (case 5 checks the AVL first), device volumes and incident report. |
| 980–989 | `static void topIpsAction() {` … | Top-10 alert-generating IPs from the max heap. |
| 990–998 | `static void alertsBySeverityAction() {` … | Severity totals (computed even when empty, but the empty case is reported first). |
| 999–1006 | `static void alertsByRuleAction() {` … | Per-rule alert totals. |
| 1007–1020 | `static void hourlyActivityAction() {` … `}` | ASCII histogram: 24 buckets scaled to at most 40 `#` characters, with a minimum width of 1 for non-zero counts so small values stay visible. |
| 1021–1027 | `static void averageResolutionAction() {` … | Average resolution time or an explanation when nothing is closed. |
| 1028–1035 | `static void dailyReportAction() {` … | Validates the day and writes the daily report file. |
| 1036–1041 | `static void weeklyReportAction() {` … | Writes the weekly report file. |
| 1042–1073 | `static void analyticsMenu() {` … `}` | Module 6 menu with nine actions. |
| 1074–1078 | `// SYSTEM MENU, FULL DEMO AND MAIN` … `static bool consoleTraceVerbose = false;` | Banner and the console's own verbose-trace flag (it mirrors what was pushed to `setTraceVerbose` so the toggle can be inverted). |
| 1079–1084 | `static void saveAction() {` … | Calls `saveAll` and prints its message, prefixing failure when it returns false. |
| 1085–1090 | `static void loadAction() {` … | Same for `loadAll`. |
| 1091–1124 | `static void systemMenu() {` … `}` | System menu: save, load, reload default topology, toggle verbose tracing (calls `setTraceVerbose`), and restore default detection. |
| 1125–1129 | `static void demoStep(int n, int total, const string &title) {` … | Prints a uniform "DEMO STEP n/total" banner for the scripted demonstration. |
| 1130–1135 | `static void runFullDemo() {` … | Prints the demonstration header. |
| 1136–1149 | `demoStep(1, 8, ...)` … | Step 1: fresh topology + detection defaults, generate 1,200 events, process the queue, count links, and print the resulting hash/AVL/trie statistics. Establishes the full pipeline in one place. |
| 1150–1153 | `demoStep(2, 8, ...)` … | Step 2: Dijkstra path from ws-04 to web-server before any failure. |
| 1154–1162 | `demoStep(3, 8, ...)` … | Step 3: cut the db-server ↔ web-server link, recompute the path (Dijkstra ignores cut links), then restore it. Demonstrates dynamic graph state. |
| 1163–1177 | `demoStep(4, 8, ...)` … | Step 4: run detection, print created/suppressed and severity totals, and peek the top of the priority queue. |
| 1178–1199 | `demoStep(5, 8, ...)` … | Step 5: process the three most urgent alerts (round-robin analyst assignment), resolve the first, mark the second false positive, print the history depth and the next priority alert. |
| 1200–1215 | `demoStep(6, 8, ...)` … | Step 6: investigate `203.0.113.66` through the hash table, show the first three events, count linked alerts, and run a trie prefix search for `198.51.100.`. |
| 1216–1227 | `demoStep(7, 8, ...)` … | Step 7: collect the suspicious timeline from the AVL and print the first five events chronologically. |
| 1228–1260 | `demoStep(8, 8, ...)` … | Step 8: analytics (top IPs via max heap, device volumes via quick sort, average resolution, hourly activity), then write the incident and weekly reports and save all state. Ends with a completion banner. |
| 1261 | `}` | Ends `runFullDemo`. |
| 1262–1263 | blank … `// ---------------- main menu ----------------` | Separator before `main`. |
| 1264–1273 | `int main() {` … | Prints the title block, then initialises detection defaults and the topology so every menu starts from a consistent state. |
| 1274–1275 | blank … `bool running = true;` | Loop flag controlled by menu option 0. |
| 1276–1304 | `while (running) {` … `}` | Main menu: prints options 1–8 plus exit, reads a choice, and dispatches to the module menus or the demo. EOF breaks the loop (so piped input terminates cleanly); invalid input just reprints. |
| 1305–1315 | `clearGraph();` … `}` | Releases every heap allocation (graph, both tries, hash, AVL, queue, history, alert heap), prints a farewell and returns 0. A tidy shutdown makes leak checkers quiet and documents ownership. |

### Notes for `main_console.cpp`

- **Validation everywhere:** every numeric input goes through `parseInt` with a sign, digit and overflow check; every menu range is validated before indexing global arrays.
- **Line-based input:** `getline` is used consistently, so a malformed token never leaves junk in the stream for the next prompt.
- **Pagination:** long listings prompt between pages and accept Enter/`q`, keeping the console usable for 1,200 events.
- **One action function per feature:** menus only dispatch; the logic lives in `*Action()` functions that print their own results.
- **The full demo is the integration test:** eight steps cover topology, failure simulation, detection, workflow, investigation, analytics, reports and persistence in a fixed order.
- **Ownership is explicit:** `main` frees all global structures before exiting, mirroring the clear functions in `structures.cpp`.

