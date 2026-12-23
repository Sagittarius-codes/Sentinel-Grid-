> **Historical chapter.** This chapter documents the code as it was before the Qt desktop GUI was replaced by the React web app and before the tracing/Displays feature was removed. Line numbers refer to that earlier revision and may not match the current tree.

# Chapter 03 — Domain Logic: Generator, Detection, Workflow, Analytics, Files

`monitor.cpp` is the "brain" of the simulator: it owns the seeded device templates, the
deterministic event generator, the detection rules and alert workflow, the investigation and
analytics queries, the text reports and the save/load persistence. `structures.cpp` provides the
mechanisms; this file decides what to do with them.

It is 995 lines; the chapter is written in two parts and merged into one gapless table. Line
numbers are 1-based and match the committed file.

## `monitor.cpp` — generator, rules, alerts, analytics, reports, persistence (995 lines)

Every function here reads or writes the globals declared in `monitor.h`. The file is the single
place where the "business rules" of the simulator live, which is why both front ends can stay
thin.

| Lines | Code | Explanation |
|---|---|---|
| 1–5 | `#include "monitor.h"` … `using namespace std;` | Includes the shared contract, the trace hook and `<fstream>` for persistence. This file is part of the restricted core, so only the allowed headers appear. |
| 6–8 | `Event events[MAX_EVENTS];` … `int eventCount = 0;` | Defines the event store declared `extern` in the header. Exactly one .cpp may define each global; everything else links against it. |
| 9–16 | `// ---------------- device templates ----------------` … | `DeviceSeed` is a local struct holding a template id/IP/type as C strings; one blank line separates it from the table. |
| 17–34 | `static const DeviceSeed seeds[] = {` … `};` | The 16 seeded devices. Order matters: it is the index space used by `initTopology`'s edge table and by `WORKSTATIONS`/`SERVERS` below. The mix is 2 routers-ish (core + dns + backup), 3 switches, 7 workstations and 6 servers. |
| 35–41 | `static const int SEED_COUNT = ...` … `static const int SERVER_COUNT = 6;` | `SEED_COUNT` is computed from the array size (so adding a seed cannot desynchronise it); `WORKSTATIONS` and `SERVERS` list the seed indices by device type so the generator can pick plausible endpoints without magic numbers scattered around. |
| 42–43 | `int deviceSeedCount() { return SEED_COUNT; }` | Exposes the count to the topology initialiser without exposing the array itself. |
| 44–49 | `void getDeviceSeed(int i, string &id, string &ip, int &type) {` … `}` | Copy-out accessor with bounds checking: invalid indices return empty strings and type `-1`, which downstream validation then rejects. |
| 50–61 | `const char *eventTypeName(int type) {` … `}` | Enum-to-text for console and GUI; the `unknown` fallback protects display code from corrupt values. |
| 62–71 | `const char *severityName(int severity) {` … `}` | Same for severity levels (`Low` … `Critical`), used by reports, the GUI and the detection page. |
| 72–75 | `void resetEvents() {` … `}` | Only resets the counter. The old elements stay in the array but are unreachable, and every index-consuming structure is cleared separately by the caller (`generateEvents`). |
| 76–78 | `// Deterministic generator...` … `static unsigned int rngState = 20261223u;` | The RNG state is a single unsigned int seeded with the project seed. Being file-scope static, it is invisible outside this file but survives across calls, which is what makes sequences reproducible. |
| 79–83 | `static int nextRand() {` … `}` | A classic linear congruential generator (multiplier 1103515245, increment 12345, 2^32 modulus). Bits 16–30 are returned, masking off the weaker low bits of an LCG. Deterministic on every platform because the arithmetic is unsigned 32-bit. |
| 84–87 | `static int randIn(int low, int high) {` … `}` | Inclusive range helper. The modulo bias is irrelevant for a simulation but the helper keeps call sites readable. |
| 88–106 | `static bool addEvent(...)` | Appends one event if capacity allows: id is `eventCount + 1` (so ids are unique and 1-based), fields are copied, counter incremented. Returns false at `MAX_EVENTS`, which silently drops surplus events rather than overflowing. |
| 107–114 | `// ---------------- simulated event generator ----------------` … | Documents the five planted patterns the generator mixes into baseline traffic; this comment is the specification the code below follows. |
| 115–118 | `static const char *BENIGN_EXT[] = ...` … `static const int BENIGN_EXT_COUNT = 6;` | External "ordinary" source IPs used in baseline traffic so not every event comes from internal devices. |
| 119–128 | `int generateEvents(int count) {` … `rngState = 20261223u;` | Clamps the request to `[100, MAX_EVENTS]`, **resets every derived structure** (events, queue, hash, AVL, observed-IP trie, alert system) and reseeds the RNG. Because the seed is fixed, calling it twice produces identical events; because indexes are cleared here, no stale state survives a regeneration. Note it does *not* reset rules/indicators/topology. |
| 129–137 | `int burst = 40 * count / 1200;` … | Splits the requested total into the planted patterns proportionally (40/50/12/8 per 1,200) and gives the remainder to pattern 5; baseline gets whatever is left. Integer arithmetic keeps the total exact for any `count` in range. |
| 138–139 | blank … `// ---- baseline traffic ----` | Separator and label for the next loop. |
| 140–175 | `for (int i = 0; i < baseline; i++) {` … `}` | One baseline event: a weighted type roll (35% connection, 20% login success, 15% file access, 15% failed login, 15% service access), severity derived from the type, a plausible service, a random server destination and a 70/30 internal/external source, at a uniformly random minute of the week. |
| 176–181 | `// ---- pattern 1: failed-login burst ...` … | 40 failed logins from `203.0.113.66` to web-server within 15 minutes on Day 2 02:00. This is the input that makes R2 (repeated failed logins) fire and drives the incident report example. |
| 182–187 | `// ---- pattern 2: connection flood` … | 50 connections from `198.51.100.23` inside 10 minutes on Day 4 14:00 → R3 (Critical connection flood). |
| 188–195 | `// ---- pattern 3: restricted-service attempts` … | 12 service accesses from `192.0.2.77` to db-server cycling telnet/rdp/sql → R4 raises High alerts. |
| 196–207 | `// ---- pattern 4: scattered blacklisted-IP activity` … | 8 events from the blacklisted IP spread over days 2, 3, 5 and 6 with mixed types; each is also caught by R1 because the IP is a suspicious indicator. |
| 208–213 | `// ---- pattern 5: unusual internal communication` … | The remainder: `ws-03` → `db-server` SQL traffic on Day 6 11:00 → R5. |
| 214–219 | `// chronological array (merge sort) -> queue ...` … `}` | Finalises the stream: merge sort by (time, id) so everything downstream can assume chronological order, then enqueue all events for FIFO ingestion. Returns the event count. |
| 220–224 | `// Every generated event waits ...` … `}` | `enqueueAllEvents` pushes every event index into the linked queue in array order (which is chronological after the sort). |
| 225–242 | `int processEventQueue() {` … `}` | Drains the queue: each dequeued index is indexed into the hash table (source, and destination when different), the AVL time tree and the observed-IP trie. Returns how many events were processed. The `continue` guard tolerates stale indices after manual event edits. |
| 243–246 | blank … `//  MODULE 3 - SUSPICIOUS ACTIVITY DETECTION` | Section banner. |
| 247–257 | `Rule rules[RULE_COUNT];` … `int simNow = 0;` | Detection globals: the rules, duplicate interval, mirrored indicator list, analysts, alerts, counters and the simulated clock. All are loaded/saved by the persistence functions. |
| 258–268 | `static void setRule(...)` | Fills one rule slot from defaults, forcing `id = idx + 1` so rule ids always match their 1-based position (the convention the queue and reports rely on) and `enabled = true`. |
| 269–283 | `void resetRules() {` … `}` | The six built-in rules: R1 suspicious indicator (single trigger, High), R2 ≥8 failed logins/10 min (High), R3 ≥25 connections/10 min (Critical), R4 restricted service (High), R5 ws→db SQL (Medium), R6 ≥30 events/30 min (Low). These thresholds are what produce the documented default result (34 alerts, 201 suppressed). |
| 284–293 | `void resetAlertSystem() {` … `}` | Clears the alert array, counters, simulated clock, priority queue and history stack, and zeroes the hash alert counts. Deliberately does **not** touch the analyst ring (it is a rotation, not alert state) nor the rules/indicators. |
| 294–302 | `int addSuspiciousIndicator(const string &ind) {` … `}` | Validates (non-empty, capacity, no duplicate in the mirror list), inserts into the trie, appends to the mirror list and returns its index, or `-1`. The mirror exists because the trie is for matching, not for listing. |
| 303–313 | `bool removeSuspiciousIndicator(const string &ind) {` … `}` | Finds the mirror position, removes from the trie (pruning empty nodes), compacts the mirror array and returns success. Both structures must agree, so a trie failure aborts the mirror edit. |
| 314–325 | `void initDetection() {` … `}` | The full detection reset: default rules, interval 5, clear indicators and install the three seeded ones (`203.0.113.66`, prefix `198.51.100.`, `192.0.2.77`), re-init the analyst ring and clear alerts. Called at startup by both front ends. |
| 326–329 | `bool isSuspiciousSource(const string &ip) {` … `}` | One trie query decides R1: any stored indicator that is a prefix of the IP matches. |
| 330–333 | `bool isRestrictedService(const string &service) {` … `}` | The telnet/rdp/sql test used by R4 and by the suspicious timeline. |
| 334–346 | `static int countRecentEvents(...)` | Windowed count for one source IP: walks backwards from the current event while `time >= cutoff` (safe because events are chronologically sorted) and counts matching IP and optional type. Stops at the first older event, so its cost is proportional to the events inside the window, not the whole array. |
| 347–382 | `static int createAlert(int eventIndex, int ruleIndex) {` … `}` | The alert factory. Rejects disabled rules, invalid events and a full alert array. Then duplicate suppression: scanning recent alerts backwards, if the same rule and source IP were raised within `duplicateInterval` minutes of this event, increment `suppressedAlertCount` and return `-1`. Otherwise it fills a new `Alert` (id = slot + 1, event link, IP, rule, severity, time, Open, no analyst, raised at `simNow`), updates the hash alert count, pushes it into the priority queue and traces the creation. |
| 383–418 | `int runDetection() {` … `}` | The detection pass: reset alerts (and therefore the queue and counts), ensure the queue is drained, then scan events once in chronological order. Each rule has a cheap precondition (type or trie test) and, where needed, a windowed count; `createAlert` decides whether it actually raises. Returns the alert count. Note that R1 and R6 can both fire on the same event, and suppression is per rule. |
| 419–428 | `const char *alertStatusName(int status) {` … `}` | Status enum to text for all UIs and the reports. |
| 429–436 | `int alertIndexById(int id) {` … `}` | Fast path assumes the common invariant `alerts[id-1].id == id`; the linear fallback handles ids that no longer match their slot (e.g. after manual edits). |
| 437–438 | `// ---------------- Module 4: alert workflow ----------------` | Section marker. |
| 439–457 | `int processNextAlert() {` … `}` | Pops heap entries until one is a valid, still-Open alert (stale entries from status changes are skipped), assigns the next analyst from the circular ring, marks it Investigating and pushes a history entry. Returns the alert index or `-1` when nothing is left to do. |
| 458–491 | `bool updateAlertStatus(int alertIndex, int newStatus) {` … `}` | Rejects out-of-range indices/statuses and no-op changes. Reopen clears analyst and resolution; Investigating assigns an analyst if none; closing (Resolved or False Positive) advances `simNow` by 15 minutes and records `resolvedTime`. The change is applied, pushed on the history stack with old and new values, and the heap is rebuilt so priority always reflects current statuses. |
| 492–505 | `bool undoLastAlertAction() {` … `}` | Pops the top history entry, finds its alert, restores status/analyst/resolvedTime and rebuilds the heap. Returns false when the stack is empty or the alert no longer exists. |
| 506–509 | blank … `//  MODULE 5 - NETWORK INVESTIGATION` | Section banner. |
| 510–520 | `int collectEventsForIp(const string &ip, int out[]) {` … `}` | Hash lookup, copy up to `MAX_EVENTS` event indices, then reverse the list. Reversal is necessary because the hash list is built by head insertion (newest first) while the UI and reports want chronological order. O(k) where k is the IP's event count. |

| 521–532 | `int collectSuspiciousTimeline(int out[]) {` … `}` | Collects every event of the week through `avlRange` (in AVL in-order, i.e. chronological), then keeps only those whose source is a suspicious indicator match or whose service is restricted. This is the "suspicious timeline" tab in the GUI. |
| 533–536 | blank … `//  MODULE 6 - SECURITY ANALYTICS` | Section banner. |
| 537–548 | `int topAlertIps(RankItem out[], int maxOut) {` … `}` | Builds a `RankItem` for every hash entry with at least one linked alert, heapifies it (max heap), then pops up to `maxOut` items into `out`. Returns how many were written. The hash's alert counts make this O(b + k log b) instead of scanning all alerts per IP. |
| 549–560 | `int rankDeviceVolumes(RankItem out[]) {` … `}` | For each device counts events where it is source **or** destination (O(d·n)), fills the output array, quick sorts it descending, and returns the device count. This is the required "quick sort does a real job" path. |
| 561–567 | `void alertSeverityCounts(int counts[5]) {` … `}` | Zeroes then tallies alerts by severity into indices 1–4 (index 0 unused). Bounds-checked so a corrupt severity cannot write out of range. |
| 568–574 | `void alertRuleCounts(int counts[RULE_COUNT]) {` … `}` | Tallies alerts per rule, mapping rule id 1..6 to index 0..5. |
| 575–582 | `void hourlyActivity(int counts[24]) {` … `}` | Buckets every event by hour of day: strip the day with `% MINUTES_PER_DAY`, divide by 60. Aggregates all seven days into 24 buckets for the charts. |
| 583–596 | `int averageResolutionMinutes() {` … `}` | Mean of `resolvedTime - raisedTime` over closed alerts (Resolved or False Positive with a valid resolved time). Uses a `long` accumulator to avoid overflow, returns `-1` when nothing is closed. |
| 597–603 | `int sortedAlertsBySeverity(int out[]) {` … `}` | Fills an index array and insertion-sorts it with the priority predicate (severity desc, time asc, id asc). Returns the count. |
| 604–607 | blank … `//  REPORTS (text files) AND PERSISTENCE` | Section banner. |
| 608–610 | `static string twoDigit(int n) {` … `}` | Zero-pads a number to two characters for `HH:MM` formatting in reports. |
| 611–617 | `static string reportTime(int minutes) {` … `}` | Converts minutes-since-start to the `D# HH:MM` display format used in report files (clamping negative remainders). |
| 618–628 | `static string safeFileToken(const string &s) {` … `}` | Sanitises an IP for use in a file name: keeps alphanumerics, `.`, `-` and `_`, replaces everything else with `_`, and falls back to `unknown` for an empty result. Prevents path tricks or invalid Windows names in `incident_<ip>.txt`. |
| 629–633 | `static string analystName(int idx) {` … `}` | Analyst index to name with `unassigned` for `-1`/out-of-range, used in the incident report. |
| 634–684 | `bool writeIncidentReport(const string &ip, string &fileName) {` … `}` | Writes `incident_<safe ip>.txt`: header with the subject IP, trie match, indexed event count and linked alert count, first/last seen times, every alert whose source is this IP (rule name, status, analyst, event link), then the chronological event history. Returns `out.good()` so disk errors are reported, and blanks `fileName` on open failure. |
| 685–696 | `static void writeSeverityAndRuleCounts(ofstream &out) {` … `}` | Shared report block printing severity and per-rule alert totals; used by both the daily and weekly reports so their formats stay consistent. |
| 697–733 | `bool writeDailyReport(int day, string &fileName) {` … `}` | Validates `day` 1..7, writes `report_daily_D<day>.txt`: the day's minute window, event count, breakdowns by type and severity, alerts raised with event times on that day, the shared severity/rule block, and the suppressed count. |
| 734–778 | `bool writeWeeklyReport(string &fileName) {` … `}` | Writes `report_weekly.txt`: global totals, suppressed count, severity/rule blocks, status counts, average resolution, top alert IPs (max heap), device volumes (quick sort) and hourly activity. It exercises four the project's structures in one file.
| 779–780 | blank … `// ---------------- save / load ----------------` | Separator before persistence. |
| 781–794 | `void rebuildIndexesFromEvents() {` … `}` | Clears the queue, hash, AVL and observed-IP trie, then re-indexes every event exactly like `processEventQueue` would. Called after a load (or a manual event edit) so all derived structures agree with `events[]`. |
| 795–804 | `bool saveAll(string &message) {` … `fdev.close();` | Opens `devices.txt`, reports a write error in `message` if it cannot, writes the device count then one `id ip type online` line per device. Explicit close flushes and surfaces errors early. |
| 805–818 | blank … `fedge.close();` | Writes `edges.txt`: counts first (only `i < to` directions so each undirected edge is saved once and self-consistency is checkable), then `u v latency active` lines with the same one-direction filter. |
| 819–830 | blank … `fev.close();` | Writes `events.txt`: count then `id src dst srcDev dstDev time type service severity` per event, with `-` for an empty service so whitespace parsing stays unambiguous. |
| 831–839 | blank … `frules.close();` | Writes `rules.txt`: duplicate interval, then `id threshold window severity enabled` per rule. Names/descriptions are not persisted because they are rebuilt by `resetRules()` on load.
| 840–846 | blank … `fblack.close();` | Writes `blacklist.txt`: indicator count then one indicator per line.
| 847–858 | blank … `falert.close();` | Writes `alerts.txt`: a header line (`alerts suppressed simNow`) then one line per alert with all workflow fields. Analyst is an index, resolved time may be `-1`.
| 859–862 | blank … `}` | Sets the exact success message and returns true. Any earlier failure returned already, so reaching here means all six files were written.
| 863–870 | `bool loadAll(string &message) {` … `}` | Opens all six files at once and fails fast with the documented message if any is missing, before mutating any state. |
| 871–885 | `// devices` … `}` | Reads and validates the device count, clears the graph, then reads each device, validating the online flag and rejecting duplicates via `addDevice`'s `-1`. Offline devices are restored afterwards.
| 886–901 | `// links` … `}` | Validates the edge count, then reads each link, checks indices and calls `addLinkByIndex` (which also rejects duplicates and bad latency), restoring cut links with `setLinkActive`.
| 902–919 | `// rules` … `}` | Reads the duplicate interval, resets rule defaults, then overlays the saved threshold/window/severity/enabled values after validating every field and the rule id order.
| 920–931 | `// suspicious indicators` … `}` | Validates the count, clears the trie and mirror list, then re-adds each indicator through the normal API so duplicates/invalid chars are rejected consistently.
| 932–950 | `// events` … `}` | Validates the count, resets the event array, reads each event field by field, validates id/time/type/severity, converts `-` back to an empty service and appends. Malformed input aborts with a specific message.
| 951 | `rebuildIndexesFromEvents();` | Rebuilds queue/hash/AVL/trie from the loaded events.
| 952–959 | blank … `}` | Reads the alert header (count, suppressed, simNow), validating ranges, after resetting the alert system.
| 960–985 | `for (int i = 0; i < ac; i++) {` … `}` | Reads each alert, validates every field including status, analyst and resolved time, assigns it, re-links the event by id with linear search, and restores the hash alert count.
| 986–990 | `suppressedAlertCount = savedSuppressed;` … `analystRingInit();` | Restores the counters, clears the history (it is a session log), rebuilds the priority queue from the loaded open alerts, and re-initialises the analyst ring (analysts are not persisted).
| 991–995 | blank … `}` | Builds the success message with the loaded counts and returns true.

### Notes for `monitor.cpp`

- **Reset scopes differ on purpose:** `generateEvents` clears events/queue/hash/AVL/trie/alerts but keeps rules, indicators and topology; `initDetection` resets rules/indicators/ring/alerts; `initTopology` resets only the graph. The GUI exposes each of these separately.
- **Determinism:** one global LCG state, fixed seed, no time or platform dependence. Calling `generateEvents(1200)` twice yields byte-identical events.
- **Suppression is per rule and per IP:** two different rules can both alert on the same event; the same rule on the same IP within the interval is counted as suppressed.
- **Alert ids are slot-based** (`idx + 1`), and `alertIndexById` has a fast path plus a linear fallback.
- **Heap staleness:** status updates rebuild the heap rather than patching it, so the "skip non-Open entries" loop in `processNextAlert` is a belt-and-braces guard.
- **Persistence is line-oriented text** with counts first; every loader validates counts and fields before trusting them, and reports a specific malformed-file message.
- **Report files** are written to the current working directory; the GUI and console share the same writers.

