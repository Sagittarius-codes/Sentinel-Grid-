#include "monitor.h"
#include "trace.h"
#include <fstream>

using namespace std;

Event events[MAX_EVENTS];
int eventCount = 0;

// ---------------- device templates ----------------
struct DeviceSeed {
    const char *id;
    const char *ip;
    int type;               // 0 router, 1 switch, 2 workstation, 3 server
};

static const DeviceSeed seeds[] = {
    {"core-router",  "10.0.0.1",  0},
    {"edge-switch-1", "10.0.0.2", 1},
    {"edge-switch-2", "10.0.0.3", 1},
    {"ws-01", "10.0.1.11", 2},
    {"ws-02", "10.0.1.12", 2},
    {"ws-03", "10.0.1.13", 2},
    {"ws-04", "10.0.1.14", 2},
    {"ws-05", "10.0.1.15", 2},
    {"ws-06", "10.0.1.16", 2},
    {"web-server", "10.0.2.10", 3},
    {"db-server", "10.0.2.20", 3},
    {"file-server", "10.0.2.30", 3},
    {"mail-server", "10.0.2.40", 3},
    {"admin-pc", "10.0.1.5", 2},
    {"dns-server", "10.0.2.50", 3},
    {"backup-server", "10.0.2.60", 3}
};

static const int SEED_COUNT = sizeof(seeds) / sizeof(seeds[0]);
static const int WORKSTATIONS[] = {3, 4, 5, 6, 7, 8, 13};
static const int WS_COUNT = 7;
static const int SERVERS[] = {9, 10, 11, 12, 14, 15};
static const int SERVER_COUNT = 6;

int deviceSeedCount() { return SEED_COUNT; }

void getDeviceSeed(int i, string &id, string &ip, int &type) {
    if (i < 0 || i >= SEED_COUNT) { id = ""; ip = ""; type = -1; return; }
    id = seeds[i].id;
    ip = seeds[i].ip;
    type = seeds[i].type;
}

// ---------------- small helpers ----------------
const char *eventTypeName(int type) {
    switch (type) {
        case EV_LOGIN_FAIL: return "login_failed";
        case EV_LOGIN_SUCCESS: return "login_success";
        case EV_CONNECTION: return "connection";
        case EV_SERVICE_ACCESS: return "service_access";
        case EV_FILE_ACCESS: return "file_access";
    }
    return "unknown";
}

const char *severityName(int severity) {
    switch (severity) {
        case SEV_LOW: return "Low";
        case SEV_MEDIUM: return "Medium";
        case SEV_HIGH: return "High";
        case SEV_CRITICAL: return "Critical";
    }
    return "Unknown";
}

void resetEvents() {
    eventCount = 0;
}

// Deterministic generator: same seed gives the same 1,200 events every run.
static unsigned int rngState = 20261223u;

static int nextRand() {
    rngState = rngState * 1103515245u + 12345u;
    return (int)((rngState >> 16) & 0x7FFF);
}

static int randIn(int low, int high) {     // inclusive
    return low + nextRand() % (high - low + 1);
}

static bool addEvent(const string &srcIp, const string &dstIp,
                     const string &srcDevice, const string &dstDevice,
                     int time, int type, const string &service, int severity) {
    if (eventCount >= MAX_EVENTS) return false;
    Event &e = events[eventCount];
    e.id = eventCount + 1;
    e.srcIp = srcIp;
    e.dstIp = dstIp;
    e.srcDevice = srcDevice;
    e.dstDevice = dstDevice;
    e.time = time;
    e.type = type;
    e.service = service;
    e.severity = severity;
    eventCount++;
    return true;
}

// ---------------- simulated event generator ----------------
// Baseline traffic plus five planted suspicious patterns:
//   1. failed-login burst from a blacklisted IP
//   2. connection flood (scan-like) from one external IP
//   3. restricted-service attempts (telnet/rdp/sql) from one external IP
//   4. scattered events from the blacklisted IP
//   5. workstation ws-03 talking SQL directly to db-server

static const char *BENIGN_EXT[] = {"203.0.113.10", "203.0.113.27", "203.0.113.41",
                                  "192.0.2.45", "192.0.2.88", "192.0.2.120"};
static const int BENIGN_EXT_COUNT = 6;

int generateEvents(int count) {
    if (count < 100) count = 100;
    if (count > MAX_EVENTS) count = MAX_EVENTS;
    resetEvents();
    queueClear();
    hashClear();
    avlClear();
    trieClear(ipTrie);
    dllClear();
    resetAlertSystem();
    rngState = 20261223u;

    // planted counts scale with the requested total (120 at 1,200 events)
    int burst = 40 * count / 1200;
    int flood = 50 * count / 1200;
    int restricted = 12 * count / 1200;
    int black = 8 * count / 1200;
    int unusual = count - burst - flood - restricted - black - (count * 1080 / 1200);
    if (unusual < 0) unusual = 0;
    int baseline = count - burst - flood - restricted - black - unusual;

    // ---- baseline traffic ----
    for (int i = 0; i < baseline; i++) {
        int roll = randIn(0, 99);
        int type;
        if (roll < 35) type = EV_CONNECTION;
        else if (roll < 55) type = EV_LOGIN_SUCCESS;
        else if (roll < 70) type = EV_FILE_ACCESS;
        else if (roll < 85) type = EV_LOGIN_FAIL;
        else type = EV_SERVICE_ACCESS;

        int severity = SEV_LOW;
        if (type == EV_LOGIN_FAIL || type == EV_SERVICE_ACCESS) severity = SEV_MEDIUM;

        string service;
        if (type == EV_SERVICE_ACCESS) {
            const char *svc[] = {"http", "https", "dns", "smtp"};
            service = svc[randIn(0, 3)];
        } else if (type == EV_FILE_ACCESS) {
            service = "smb";
        }

        int dstIdx = SERVERS[randIn(0, SERVER_COUNT - 1)];
        string srcIp, srcDev, dstIp, dstDev;
        int srcType;
        getDeviceSeed(dstIdx, dstDev, dstIp, srcType);

        if (randIn(0, 99) < 70) {
            int srcIdx = WORKSTATIONS[randIn(0, WS_COUNT - 1)];
            int t;
            getDeviceSeed(srcIdx, srcDev, srcIp, t);
        } else {
            srcIp = BENIGN_EXT[randIn(0, BENIGN_EXT_COUNT - 1)];
            srcDev = "external";
        }
        addEvent(srcIp, dstIp, srcDev, dstDev, randIn(0, MINUTES_PER_WEEK - 1),
                 type, service, severity);
    }

    // ---- pattern 1: failed-login burst from the blacklisted IP ----
    int burstStart = MINUTES_PER_DAY + 120;       // Day 2, 02:00
    for (int i = 0; i < burst; i++)
        addEvent("203.0.113.66", "10.0.2.10", "external", "web-server",
                 burstStart + randIn(0, 14), EV_LOGIN_FAIL, "", SEV_MEDIUM);

    // ---- pattern 2: connection flood ----
    int floodStart = 3 * MINUTES_PER_DAY + 840;   // Day 4, 14:00
    for (int i = 0; i < flood; i++)
        addEvent("198.51.100.23", "10.0.2.10", "external", "web-server",
                 floodStart + randIn(0, 9), EV_CONNECTION, "", SEV_LOW);

    // ---- pattern 3: restricted-service attempts ----
    int resStart = 4 * MINUTES_PER_DAY + 180;     // Day 5, 03:00
    const char *restrictedSvc[] = {"telnet", "rdp", "sql"};
    for (int i = 0; i < restricted; i++)
        addEvent("192.0.2.77", "10.0.2.20", "external", "db-server",
                 resStart + randIn(0, 29), EV_SERVICE_ACCESS,
                 restrictedSvc[i % 3], SEV_HIGH);

    // ---- pattern 4: scattered blacklisted-IP activity ----
    const int blackDays[] = {2, 3, 5, 6};         // day offsets 0..6
    const int blackType[] = {EV_LOGIN_FAIL, EV_SERVICE_ACCESS, EV_CONNECTION, EV_LOGIN_FAIL};
    for (int i = 0; i < black; i++) {
        int day = blackDays[i % 4];
        int t = day * MINUTES_PER_DAY + randIn(360, 1320);
        if (t >= MINUTES_PER_WEEK) t = MINUTES_PER_WEEK - 1;
        const char *svc = (blackType[i % 4] == EV_SERVICE_ACCESS) ? "rdp" : "";
        addEvent("203.0.113.66", "10.0.2.10", "external", "web-server",
                 t, blackType[i % 4], svc, SEV_MEDIUM);
    }

    // ---- pattern 5: unusual internal communication ----
    int unusualStart = 5 * MINUTES_PER_DAY + 660; // Day 6, 11:00
    for (int i = 0; i < unusual; i++)
        addEvent("10.0.1.13", "10.0.2.20", "ws-03", "db-server",
                 unusualStart + randIn(0, 19), EV_SERVICE_ACCESS, "sql", SEV_MEDIUM);

    // chronological array (merge sort) -> queue (FIFO ingestion pipeline)
    mergeSortEvents();
    enqueueAllEvents();
    return eventCount;
}

// Every generated event waits in the linked queue until it is processed.
void enqueueAllEvents() {
    for (int i = 0; i < eventCount; i++) enqueueEvent(i);
}

// Dequeue one event at a time and index it in the hash table (both IPs)
// and in the time AVL tree. The queue is empty afterwards.
int processEventQueue() {
    int processed = 0;
    int idx;
    while ((idx = dequeueEvent()) != -1) {
        if (idx < 0 || idx >= eventCount) continue;
        const Event &e = events[idx];
        hashInsertEvent(e.srcIp, idx);
        if (e.dstIp != e.srcIp) hashInsertEvent(e.dstIp, idx);
        avlInsert(e.time, idx);
        trieInsert(ipTrie, e.srcIp);
        if (e.dstIp != e.srcIp) trieInsert(ipTrie, e.dstIp);
        processed++;
    }
    return processed;
}

// ===========================================================
//  MODULE 3 - SUSPICIOUS ACTIVITY DETECTION
// ===========================================================
Rule rules[RULE_COUNT];
int duplicateInterval = 5;
string suspiciousList[MAX_INDICATORS];
int suspiciousCount = 0;
string analysts[MAX_ANALYSTS] = {"Ayesha Khan", "Bilal Ahmed", "Sara Iqbal",
                                 "Usman Tariq", "Hina Raza"};

Alert alerts[MAX_ALERTS];
int alertCount = 0;
int suppressedAlertCount = 0;
int simNow = 0;

static void setRule(int idx, const char *name, const char *desc, int threshold,
                    int window, int severity) {
    rules[idx].id = idx + 1;
    rules[idx].name = name;
    rules[idx].description = desc;
    rules[idx].threshold = threshold;
    rules[idx].window = window;
    rules[idx].severity = severity;
    rules[idx].enabled = true;
}

void resetRules() {
    setRule(0, "R1 Suspicious IP indicator",
            "Source IP matches a suspicious IP or prefix in the indicator trie", 0, 0, SEV_HIGH);
    setRule(1, "R2 Repeated failed logins",
            "Failed logins from one source IP inside the window reach the threshold", 8, 10, SEV_HIGH);
    setRule(2, "R3 Connection flood",
            "Connection events from one source IP inside the window reach the threshold", 25, 10, SEV_CRITICAL);
    setRule(3, "R4 Restricted service access",
            "Service access to telnet, rdp or sql", 0, 0, SEV_HIGH);
    setRule(4, "R5 Unusual internal communication",
            "Workstation (not admin-pc) talks directly to db-server using sql", 0, 0, SEV_MEDIUM);
    setRule(5, "R6 High event frequency",
            "Events of any type from one source IP inside the window reach the threshold", 30, 30, SEV_LOW);
}

void resetAlertSystem() {
    for (int i = 0; i < alertCount; i++) alerts[i] = Alert();
    alertCount = 0;
    suppressedAlertCount = 0;
    simNow = 0;
    alertHeapClear();
    historyClear();
    hashClearAlertCounts();
}

int addSuspiciousIndicator(const string &ind) {
    if (ind.empty() || suspiciousCount >= MAX_INDICATORS) return -1;
    for (int i = 0; i < suspiciousCount; i++)
        if (suspiciousList[i] == ind) return -1;
    if (!trieInsert(suspiciousTrie, ind)) return -1;
    suspiciousList[suspiciousCount++] = ind;
    return suspiciousCount - 1;
}

bool removeSuspiciousIndicator(const string &ind) {
    int pos = -1;
    for (int i = 0; i < suspiciousCount; i++)
        if (suspiciousList[i] == ind) { pos = i; break; }
    if (pos == -1) return false;
    if (!trieRemove(suspiciousTrie, ind)) return false;
    for (int i = pos; i < suspiciousCount - 1; i++) suspiciousList[i] = suspiciousList[i + 1];
    suspiciousList[--suspiciousCount] = "";
    return true;
}

void initDetection() {
    resetRules();
    duplicateInterval = 5;
    suspiciousCount = 0;
    trieClear(suspiciousTrie);
    addSuspiciousIndicator("203.0.113.66");
    addSuspiciousIndicator("198.51.100.");
    addSuspiciousIndicator("192.0.2.77");
    analystRingInit();
    resetAlertSystem();
}

bool isSuspiciousSource(const string &ip) {
    return trieContainsPrefix(suspiciousTrie, ip);
}

bool isRestrictedService(const string &service) {
    return service == "telnet" || service == "rdp" || service == "sql";
}

// Count events like the one at index inside [time-window, time], including it.
static int countRecentEvents(int index, const string &srcIp, int typeFilter, int window) {
    int cutoff = events[index].time - window;
    int count = 0;
    for (int j = index; j >= 0; j--) {
        if (events[j].time < cutoff) break;
        if (events[j].srcIp != srcIp) continue;
        if (typeFilter >= 0 && events[j].type != typeFilter) continue;
        count++;
    }
    return count;
}

static int createAlert(int eventIndex, int ruleIndex) {
    if (ruleIndex < 0 || ruleIndex >= RULE_COUNT || !rules[ruleIndex].enabled) return -1;
    if (eventIndex < 0 || eventIndex >= eventCount) return -1;
    if (alertCount >= MAX_ALERTS) return -1;
    const Event &e = events[eventIndex];

    // duplicate suppression: same rule + same source IP inside the configured interval
    for (int j = alertCount - 1; j >= 0; j--) {
        if (alerts[j].ruleId != rules[ruleIndex].id) continue;
        if (alerts[j].srcIp != e.srcIp) continue;
        if (e.time - alerts[j].time <= duplicateInterval) {
            suppressedAlertCount++;
            trace("alerts", "create", "suppressed", e.srcIp, ruleIndex, e.id);
            return -1;
        }
    }

    int idx = alertCount++;
    Alert &a = alerts[idx];
    a.id = idx + 1;
    a.eventId = e.id;
    a.eventIndex = eventIndex;
    a.srcIp = e.srcIp;
    a.ruleId = rules[ruleIndex].id;
    a.severity = rules[ruleIndex].severity;
    a.time = e.time;
    a.status = ALERT_OPEN;
    a.analyst = -1;
    a.raisedTime = simNow;
    a.resolvedTime = -1;
    hashAddAlert(e.srcIp);
    alertHeapPush(idx);
    trace("alerts", "create", "new", e.srcIp, idx, rules[ruleIndex].id);
    return idx;
}

int runDetection() {
    resetAlertSystem();
    if (queueSize() > 0) processEventQueue();      // make sure every event is indexed
    if (eventCount == 0) return 0;

    for (int i = 0; i < eventCount; i++) {
        const Event &e = events[i];

        if (rules[0].enabled && isSuspiciousSource(e.srcIp))
            createAlert(i, 0);

        if (rules[1].enabled && e.type == EV_LOGIN_FAIL) {
            int count = countRecentEvents(i, e.srcIp, EV_LOGIN_FAIL, rules[1].window);
            if (count >= rules[1].threshold) createAlert(i, 1);
        }

        if (rules[2].enabled && e.type == EV_CONNECTION) {
            int count = countRecentEvents(i, e.srcIp, EV_CONNECTION, rules[2].window);
            if (count >= rules[2].threshold) createAlert(i, 2);
        }

        if (rules[3].enabled && e.type == EV_SERVICE_ACCESS && isRestrictedService(e.service))
            createAlert(i, 3);

        if (rules[4].enabled && e.srcDevice.size() >= 3 && e.srcDevice.substr(0, 3) == "ws-" &&
            e.dstDevice == "db-server" && e.service == "sql")
            createAlert(i, 4);

        if (rules[5].enabled) {
            int count = countRecentEvents(i, e.srcIp, -1, rules[5].window);
            if (count >= rules[5].threshold) createAlert(i, 5);
        }
    }
    return alertCount;
}

const char *alertStatusName(int status) {
    switch (status) {
        case ALERT_OPEN: return "Open";
        case ALERT_INVESTIGATING: return "Investigating";
        case ALERT_RESOLVED: return "Resolved";
        case ALERT_FALSE_POSITIVE: return "False Positive";
    }
    return "Unknown";
}

int alertIndexById(int id) {
    if (id < 1 || id > alertCount) return -1;
    if (alerts[id - 1].id == id) return id - 1;
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].id == id) return i;
    return -1;
}

// ---------------- Module 4: alert workflow ----------------
int processNextAlert() {
    while (alertHeapSize() > 0) {
        int idx = alertHeapPop();
        if (idx < 0 || idx >= alertCount) continue;
        Alert &a = alerts[idx];
        if (a.status != ALERT_OPEN) continue;      // skip stale heap entries

        int oldAnalyst = a.analyst;
        int analyst = analystRingNext();           // circular queue gives the next analyst
        a.status = ALERT_INVESTIGATING;
        a.analyst = analyst;
        a.resolvedTime = -1;
        historyPush("Alert investigated", a.id, ALERT_OPEN, ALERT_INVESTIGATING,
                    oldAnalyst, a.analyst, -1, -1, simNow);
        trace("alerts", "process", "assignAnalyst", a.srcIp, a.id, a.analyst);
        return idx;
    }
    return -1;
}

bool updateAlertStatus(int alertIndex, int newStatus) {
    if (alertIndex < 0 || alertIndex >= alertCount) return false;
    if (newStatus < ALERT_OPEN || newStatus > ALERT_FALSE_POSITIVE) return false;
    Alert &a = alerts[alertIndex];
    if (a.status == newStatus) return false;

    int oldStatus = a.status, oldAnalyst = a.analyst, oldResolved = a.resolvedTime;
    int newAnalyst = a.analyst, newResolved = a.resolvedTime;
    string action;

    if (newStatus == ALERT_OPEN) {
        newAnalyst = -1;
        newResolved = -1;
        action = "Alert reopened";
    } else if (newStatus == ALERT_INVESTIGATING) {
        if (newAnalyst < 0) newAnalyst = analystRingNext();
        newResolved = -1;
        action = "Alert set to Investigating";
    } else {
        simNow += 15;                              // simulated investigation effort
        newResolved = simNow;
        action = (newStatus == ALERT_RESOLVED) ? "Alert resolved" : "Alert marked false positive";
    }

    a.status = newStatus;
    a.analyst = newAnalyst;
    a.resolvedTime = newResolved;
    historyPush(action, a.id, oldStatus, newStatus, oldAnalyst, newAnalyst,
                oldResolved, newResolved, simNow);
    rebuildAlertHeap();
    trace("alerts", "status", "update", a.srcIp, a.id, newStatus);
    return true;
}

bool undoLastAlertAction() {
    HistoryNode h;
    if (!historyPop(h)) return false;
    int idx = alertIndexById(h.alertId);
    if (idx < 0) return false;
    Alert &a = alerts[idx];
    a.status = h.oldStatus;
    a.analyst = h.oldAnalyst;
    a.resolvedTime = h.oldResolvedTime;
    rebuildAlertHeap();
    trace("alerts", "undo", "restore", a.srcIp, a.id, h.oldStatus);
    return true;
}

// ===========================================================
//  MODULE 5 - NETWORK INVESTIGATION
// ===========================================================
int collectEventsForIp(const string &ip, int out[]) {
    HashEntry *e = hashFind(ip);
    if (!e) return 0;
    int n = 0;
    for (EventPtr *p = e->events; p && n < MAX_EVENTS; p = p->next)
        out[n++] = p->eventIndex;
    for (int i = 0; i < n / 2; i++) {
        int tmp = out[i]; out[i] = out[n - 1 - i]; out[n - 1 - i] = tmp;
    }
    return n;
}

int collectSuspiciousTimeline(int out[]) {
    int temp[MAX_EVENTS];
    int total = avlRange(0, MINUTES_PER_WEEK - 1, temp);
    int n = 0;
    for (int i = 0; i < total; i++) {
        const Event &e = events[temp[i]];
        if (isSuspiciousSource(e.srcIp) || isRestrictedService(e.service))
            out[n++] = temp[i];
    }
    return n;
}

// ===========================================================
//  MODULE 6 - SECURITY ANALYTICS
// ===========================================================
int topAlertIps(RankItem out[], int maxOut) {
    RankItem heap[MAX_EVENTS];
    int n = 0;
    for (int b = 0; b < HASH_SIZE; b++)
        for (HashEntry *e = hashTable[b]; e; e = e->next)
            if (e->alertCount > 0 && n < MAX_EVENTS)
                heap[n++] = RankItem(e->key, e->alertCount);
    maxHeapBuildRank(heap, n);
    int k = 0;
    while (n > 0 && k < maxOut) out[k++] = maxHeapPopRank(heap, n);
    return k;
}

int rankDeviceVolumes(RankItem out[]) {
    for (int i = 0; i < deviceCount; i++) {
        int count = 0;
        for (int j = 0; j < eventCount; j++)
            if (events[j].srcDevice == devices[i].id || events[j].dstDevice == devices[i].id)
                count++;
        out[i] = RankItem(devices[i].id, count);
    }
    if (deviceCount > 0) quickSortRanks(out, 0, deviceCount - 1);
    return deviceCount;
}

void alertSeverityCounts(int counts[5]) {
    for (int i = 0; i < 5; i++) counts[i] = 0;
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].severity >= 1 && alerts[i].severity <= 4)
            counts[alerts[i].severity]++;
}

void alertRuleCounts(int counts[RULE_COUNT]) {
    for (int i = 0; i < RULE_COUNT; i++) counts[i] = 0;
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].ruleId >= 1 && alerts[i].ruleId <= RULE_COUNT)
            counts[alerts[i].ruleId - 1]++;
}

void hourlyActivity(int counts[24]) {
    for (int i = 0; i < 24; i++) counts[i] = 0;
    for (int i = 0; i < eventCount; i++) {
        int hour = (events[i].time % MINUTES_PER_DAY) / 60;
        if (hour >= 0 && hour < 24) counts[hour]++;
    }
}

int averageResolutionMinutes() {
    long total = 0;
    int n = 0;
    for (int i = 0; i < alertCount; i++) {
        if ((alerts[i].status == ALERT_RESOLVED || alerts[i].status == ALERT_FALSE_POSITIVE) &&
            alerts[i].resolvedTime >= 0) {
            total += alerts[i].resolvedTime - alerts[i].raisedTime;
            n++;
        }
    }
    if (n == 0) return -1;
    return (int)(total / n);
}

int sortedAlertsBySeverity(int out[]) {
    int n = alertCount;
    for (int i = 0; i < n; i++) out[i] = i;
    if (n > 1) insertionSortAlertIndices(out, n);
    return n;
}

// ===========================================================
//  REPORTS (text files) AND PERSISTENCE
// ===========================================================
static string twoDigit(int n) {
    return (n < 10 ? "0" : "") + to_string(n);
}

static string reportTime(int minutes) {
    int day = minutes / MINUTES_PER_DAY + 1;
    int m = minutes % MINUTES_PER_DAY;
    if (m < 0) m = 0;
    return "D" + to_string(day) + " " + twoDigit(m / 60) + ":" + twoDigit(m % 60);
}

static string safeFileToken(const string &s) {
    string out;
    for (int i = 0; i < (int)s.size(); i++) {
        char c = s[i];
        bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
                  (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '_';
        out += ok ? c : '_';
    }
    return out.empty() ? "unknown" : out;
}

static string analystName(int idx) {
    if (idx < 0 || idx >= MAX_ANALYSTS) return "unassigned";
    return analysts[idx];
}

bool writeIncidentReport(const string &ip, string &fileName) {
    fileName = "incident_" + safeFileToken(ip) + ".txt";
    ofstream out(fileName.c_str());
    if (!out) { fileName = ""; return false; }

    int idx[MAX_EVENTS];
    int n = collectEventsForIp(ip, idx);
    HashEntry *entry = hashFind(ip);
    int linkedAlerts = entry ? entry->alertCount : 0;

    out << "SENTINEL GRID - INCIDENT INVESTIGATION REPORT\n";
    out << "=============================================\n";
    out << "Subject IP        : " << ip << "\n";
    out << "Suspicious match  : " << (isSuspiciousSource(ip) ? "yes (trie prefix/indicator)" : "no") << "\n";
    out << "Indexed events    : " << n << "\n";
    out << "Alerts linked     : " << linkedAlerts << "\n";
    if (n > 0) {
        out << "First seen        : " << reportTime(events[idx[0]].time) << "\n";
        out << "Last seen         : " << reportTime(events[idx[n - 1]].time) << "\n";
    }

    out << "\nALERTS LINKED TO THIS SOURCE IP\n";
    int alertLines = 0;
    for (int i = 0; i < alertCount; i++) {
        const Alert &a = alerts[i];
        if (a.srcIp != ip) continue;
        int r = a.ruleId - 1;
        out << "  #" << a.id << " | " << severityName(a.severity) << " | "
            << (r >= 0 && r < RULE_COUNT ? rules[r].name : "Unknown rule")
            << " | status " << alertStatusName(a.status)
            << " | analyst " << analystName(a.analyst)
            << " | event " << a.eventId << " at " << reportTime(a.time) << "\n";
        alertLines++;
    }
    if (alertLines == 0) out << "  none\n";

    out << "\nCHRONOLOGICAL EVENT HISTORY\n";
    for (int i = 0; i < n; i++) {
        const Event &e = events[idx[i]];
        out << "  " << reportTime(e.time) << " | id " << e.id << " | " << eventTypeName(e.type)
            << " | sev " << severityName(e.severity) << " | " << e.srcIp << " -> " << e.dstIp
            << " | " << e.srcDevice << " -> " << e.dstDevice;
        if (!e.service.empty()) out << " | " << e.service;
        out << "\n";
    }
    if (n == 0) out << "  no events recorded for this IP\n";

    out << "\nGenerated from simulated data only. No real system was contacted.\n";
    return out.good();
}

static void writeSeverityAndRuleCounts(ofstream &out) {
    int sev[5];
    alertSeverityCounts(sev);
    out << "Alerts by severity:\n";
    for (int s = 1; s <= 4; s++) out << "  " << severityName(s) << ": " << sev[s] << "\n";
    int rc[RULE_COUNT];
    alertRuleCounts(rc);
    out << "Alerts by rule:\n";
    for (int r = 0; r < RULE_COUNT; r++)
        out << "  " << rules[r].name << ": " << rc[r] << "\n";
}

bool writeDailyReport(int day, string &fileName) {
    if (day < 1 || day > 7) return false;
    fileName = "report_daily_D" + to_string(day) + ".txt";
    ofstream out(fileName.c_str());
    if (!out) { fileName = ""; return false; }

    int start = (day - 1) * MINUTES_PER_DAY;
    int end = start + MINUTES_PER_DAY - 1;
    int byType[EVENT_TYPE_COUNT] = {0};
    int bySev[5] = {0};
    int evCount = 0;
    for (int i = 0; i < eventCount; i++) {
        if (events[i].time < start || events[i].time > end) continue;
        evCount++;
        if (events[i].type >= 0 && events[i].type < EVENT_TYPE_COUNT) byType[events[i].type]++;
        if (events[i].severity >= 1 && events[i].severity <= 4) bySev[events[i].severity]++;
    }
    int dayAlerts = 0;
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].time >= start && alerts[i].time <= end) dayAlerts++;

    out << "SENTINEL GRID - DAILY SECURITY REPORT - DAY " << day << "\n";
    out << "===============================================\n";
    out << "Window: " << reportTime(start) << " to " << reportTime(end) << "\n";
    out << "Events: " << evCount << "\n";
    out << "Events by type:\n";
    for (int t = 0; t < EVENT_TYPE_COUNT; t++)
        out << "  " << eventTypeName(t) << ": " << byType[t] << "\n";
    out << "Events by severity:\n";
    for (int s = 1; s <= 4; s++) out << "  " << severityName(s) << ": " << bySev[s] << "\n";
    out << "Alerts raised with event time on this day: " << dayAlerts << "\n";
    writeSeverityAndRuleCounts(out);
    out << "Duplicate alerts suppressed in the latest detection run: " << suppressedAlertCount << "\n";
    out << "\nSimulated data only.\n";
    return out.good();
}

bool writeWeeklyReport(string &fileName) {
    fileName = "report_weekly.txt";
    ofstream out(fileName.c_str());
    if (!out) { fileName = ""; return false; }

    out << "SENTINEL GRID - WEEKLY SECURITY REPORT\n";
    out << "======================================\n";
    out << "Devices: " << deviceCount << ", Events: " << eventCount << ", Alerts: " << alertCount << "\n";
    out << "Alerts suppressed as duplicates: " << suppressedAlertCount << "\n";
    writeSeverityAndRuleCounts(out);

    int statusCount[4] = {0};
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].status >= 0 && alerts[i].status <= 3) statusCount[alerts[i].status]++;
    out << "Alerts by status:\n";
    for (int s = 0; s < 4; s++) out << "  " << alertStatusName(s) << ": " << statusCount[s] << "\n";

    int avg = averageResolutionMinutes();
    out << "Average alert resolution time: ";
    if (avg < 0) out << "no closed alerts yet\n";
    else out << avg << " simulated minutes\n";

    out << "\nTop alert-generating IPs:\n";
    RankItem top[10];
    int n = topAlertIps(top, 10);
    if (n == 0) out << "  none\n";
    for (int i = 0; i < n; i++)
        out << "  " << (i + 1) << ". " << top[i].name << " - " << top[i].score << " alerts\n";

    out << "\nDevice event volume:\n";
    RankItem dev[MAX_DEVICES];
    int dn = rankDeviceVolumes(dev);
    for (int i = 0; i < dn; i++)
        out << "  " << dev[i].name << ": " << dev[i].score << " events\n";

    int hourly[24];
    hourlyActivity(hourly);
    out << "\nHourly activity (all 7 days, UTC-style hour 0-23):\n";
    for (int h = 0; h < 24; h++)
        out << "  " << twoDigit(h) << ":00 " << hourly[h] << "\n";

    out << "\nSimulated data only.\n";
    return out.good();
}

// ---------------- save / load ----------------
void rebuildIndexesFromEvents() {
    queueClear();
    hashClear();
    avlClear();
    trieClear(ipTrie);
    for (int i = 0; i < eventCount; i++) {
        const Event &e = events[i];
        hashInsertEvent(e.srcIp, i);
        if (e.dstIp != e.srcIp) hashInsertEvent(e.dstIp, i);
        avlInsert(e.time, i);
        trieInsert(ipTrie, e.srcIp);
        if (e.dstIp != e.srcIp) trieInsert(ipTrie, e.dstIp);
    }
}

bool saveAll(string &message) {
    // devices
    ofstream fdev("devices.txt");
    if (!fdev) { message = "Cannot write devices.txt"; return false; }
    fdev << deviceCount << "\n";
    for (int i = 0; i < deviceCount; i++)
        fdev << devices[i].id << " " << devices[i].ip << " " << devices[i].type << " "
             << (devices[i].online ? 1 : 0) << "\n";
    fdev.close();

    // links (undirected, saved once)
    ofstream fedge("edges.txt");
    if (!fedge) { message = "Cannot write edges.txt"; return false; }
    int edgeCount = 0;
    for (int i = 0; i < deviceCount; i++)
        for (AdjNode *n = devices[i].head; n; n = n->next)
            if (i < n->to) edgeCount++;
    fedge << edgeCount << "\n";
    for (int i = 0; i < deviceCount; i++)
        for (AdjNode *n = devices[i].head; n; n = n->next)
            if (i < n->to)
                fedge << i << " " << n->to << " " << n->latency << " " << (n->active ? 1 : 0) << "\n";
    fedge.close();

    // events
    ofstream fev("events.txt");
    if (!fev) { message = "Cannot write events.txt"; return false; }
    fev << eventCount << "\n";
    for (int i = 0; i < eventCount; i++) {
        const Event &e = events[i];
        fev << e.id << " " << e.srcIp << " " << e.dstIp << " " << e.srcDevice << " "
            << e.dstDevice << " " << e.time << " " << e.type << " "
            << (e.service.empty() ? "-" : e.service) << " " << e.severity << "\n";
    }
    fev.close();

    // rules + duplicate interval
    ofstream frules("rules.txt");
    if (!frules) { message = "Cannot write rules.txt"; return false; }
    frules << duplicateInterval << "\n";
    for (int r = 0; r < RULE_COUNT; r++)
        frules << rules[r].id << " " << rules[r].threshold << " " << rules[r].window << " "
               << rules[r].severity << " " << (rules[r].enabled ? 1 : 0) << "\n";
    frules.close();

    // suspicious indicators
    ofstream fblack("blacklist.txt");
    if (!fblack) { message = "Cannot write blacklist.txt"; return false; }
    fblack << suspiciousCount << "\n";
    for (int i = 0; i < suspiciousCount; i++) fblack << suspiciousList[i] << "\n";
    fblack.close();

    // alerts
    ofstream falert("alerts.txt");
    if (!falert) { message = "Cannot write alerts.txt"; return false; }
    falert << alertCount << " " << suppressedAlertCount << " " << simNow << "\n";
    for (int i = 0; i < alertCount; i++) {
        const Alert &a = alerts[i];
        falert << a.id << " " << a.eventId << " " << a.srcIp << " " << a.ruleId << " "
               << a.severity << " " << a.time << " " << a.status << " " << a.analyst << " "
               << a.raisedTime << " " << a.resolvedTime << "\n";
    }
    falert.close();

    message = "Saved devices.txt, edges.txt, events.txt, rules.txt, blacklist.txt, alerts.txt";
    return true;
}

bool loadAll(string &message) {
    ifstream fdev("devices.txt"), fedge("edges.txt"), fev("events.txt"),
        falert("alerts.txt"), frules("rules.txt"), fblack("blacklist.txt");
    if (!fdev || !fedge || !fev || !falert || !frules || !fblack) {
        message = "Missing save file(s). Save first (devices, edges, events, rules, blacklist, alerts).";
        return false;
    }

    // devices
    int dc = 0;
    if (!(fdev >> dc) || dc < 0 || dc > MAX_DEVICES) { message = "devices.txt is malformed."; return false; }
    clearGraph();
    for (int i = 0; i < dc; i++) {
        string id, ip;
        int type, online;
        if (!(fdev >> id >> ip >> type >> online) || (online != 0 && online != 1)) {
            message = "devices.txt is malformed."; return false;
        }
        int idx = addDevice(id, ip, type);
        if (idx == -1) { message = "devices.txt has a duplicate or invalid device."; return false; }
        if (!online) setDeviceOnline(idx, false);
    }

    // links
    int ec = 0;
    if (!(fedge >> ec) || ec < 0 || ec > MAX_DEVICES * MAX_DEVICES) {
        message = "edges.txt is malformed."; return false;
    }
    for (int i = 0; i < ec; i++) {
        int u, v, latency, active;
        if (!(fedge >> u >> v >> latency >> active) || (active != 0 && active != 1)) {
            message = "edges.txt is malformed."; return false;
        }
        if (u < 0 || v < 0 || u >= deviceCount || v >= deviceCount || !addLinkByIndex(u, v, latency)) {
            message = "edges.txt has an invalid or duplicate link."; return false;
        }
        if (!active) setLinkActive(devices[u].id, devices[v].id, false);
    }

    // rules
    int dup = 0;
    if (!(frules >> dup) || dup < 0 || dup > MINUTES_PER_DAY) { message = "rules.txt is malformed."; return false; }
    resetRules();
    duplicateInterval = dup;
    for (int r = 0; r < RULE_COUNT; r++) {
        int id, threshold, window, severity, enabled;
        if (!(frules >> id >> threshold >> window >> severity >> enabled) ||
            id != r + 1 || threshold < 0 || threshold > 100000 || window < 0 || window > MINUTES_PER_WEEK ||
            severity < 1 || severity > 4 || (enabled != 0 && enabled != 1)) {
            message = "rules.txt is malformed."; return false;
        }
        rules[r].threshold = threshold;
        rules[r].window = window;
        rules[r].severity = severity;
        rules[r].enabled = (enabled == 1);
    }

    // suspicious indicators
    int sc = 0;
    if (!(fblack >> sc) || sc < 0 || sc > MAX_INDICATORS) { message = "blacklist.txt is malformed."; return false; }
    suspiciousCount = 0;
    trieClear(suspiciousTrie);
    for (int i = 0; i < sc; i++) {
        string ind;
        if (!(fblack >> ind) || addSuspiciousIndicator(ind) == -1) {
            message = "blacklist.txt has an invalid indicator."; return false;
        }
    }

    // events
    int evCount = 0;
    if (!(fev >> evCount) || evCount < 0 || evCount > MAX_EVENTS) { message = "events.txt is malformed."; return false; }
    resetEvents();
    dllClear();
    for (int i = 0; i < evCount; i++) {
        Event e;
        string service;
        if (!(fev >> e.id >> e.srcIp >> e.dstIp >> e.srcDevice >> e.dstDevice
                  >> e.time >> e.type >> service >> e.severity)) {
            message = "events.txt is malformed."; return false;
        }
        if (e.id <= 0 || e.time < 0 || e.time >= MINUTES_PER_WEEK ||
            e.type < 0 || e.type >= EVENT_TYPE_COUNT || e.severity < 1 || e.severity > 4) {
            message = "events.txt has an invalid event field."; return false;
        }
        e.service = (service == "-") ? "" : service;
        events[eventCount++] = e;
    }
    rebuildIndexesFromEvents();

    // alerts
    resetAlertSystem();
    int ac = 0, savedSuppressed = 0, savedSimNow = 0;
    if (!(falert >> ac >> savedSuppressed >> savedSimNow) ||
        ac < 0 || ac > MAX_ALERTS || savedSuppressed < 0 || savedSimNow < 0) {
        message = "alerts.txt is malformed."; return false;
    }
    for (int i = 0; i < ac; i++) {
        int id, eventId, ruleId, severity, time, status, analyst, raised, resolved;
        string srcIp;
        if (!(falert >> id >> eventId >> srcIp >> ruleId >> severity >> time >> status
                      >> analyst >> raised >> resolved)) {
            message = "alerts.txt is malformed."; return false;
        }
        if (id <= 0 || ruleId < 1 || ruleId > RULE_COUNT || severity < 1 || severity > 4 ||
            time < 0 || time >= MINUTES_PER_WEEK || status < 0 || status > 3 ||
            analyst < -1 || analyst >= MAX_ANALYSTS || resolved < -1) {
            message = "alerts.txt has an invalid alert field."; return false;
        }
        Alert &a = alerts[alertCount++];
        a.id = id;
        a.eventId = eventId;
        a.eventIndex = linearSearchEventById(eventId);
        a.srcIp = srcIp;
        a.ruleId = ruleId;
        a.severity = severity;
        a.time = time;
        a.status = status;
        a.analyst = analyst;
        a.raisedTime = raised;
        a.resolvedTime = resolved;
        hashAddAlert(srcIp);
    }
    suppressedAlertCount = savedSuppressed;
    simNow = savedSimNow;
    historyClear();
    rebuildAlertHeap();
    analystRingInit();

    message = "Loaded saved state from text files (" + to_string(deviceCount) + " devices, " +
              to_string(eventCount) + " events, " + to_string(alertCount) + " alerts).";
    return true;
}
