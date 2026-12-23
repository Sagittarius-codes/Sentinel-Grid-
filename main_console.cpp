#include "monitor.h"
#include "trace.h"
#include <iostream>

using namespace std;

// ---------------- input helpers ----------------
static string trim(const string &s) {
    int a = 0, b = (int)s.size() - 1;
    while (a <= b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) a++;
    while (b >= a && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r')) b--;
    return (a > b) ? "" : s.substr(a, b - a + 1);
}

static bool parseInt(const string &s, int &out) {
    string t = trim(s);
    if (t.empty()) return false;
    int i = 0, sign = 1;
    if (t[0] == '-' || t[0] == '+') { sign = (t[0] == '-') ? -1 : 1; i = 1; }
    if (i >= (int)t.size()) return false;
    long value = 0;
    for (; i < (int)t.size(); i++) {
        if (t[i] < '0' || t[i] > '9') return false;
        value = value * 10 + (t[i] - '0');
        if (value > 1000000000L) return false;
    }
    out = (int)(sign * value);
    return true;
}

static bool readInt(const string &prompt, int &out) {
    string line;
    cout << prompt;
    if (!getline(cin, line)) return false;
    if (!parseInt(line, out)) { cout << "  Invalid number, try again.\n"; return false; }
    return true;
}

static int askInt(const string &prompt) {
    int value;
    while (true) {
        if (readInt(prompt, value)) return value;
    }
}

static string readString(const string &prompt) {
    string line;
    cout << prompt;
    if (!getline(cin, line)) return "";
    return trim(line);
}

// ---------------- formatting helpers ----------------
static string padRight(const string &s, int width) {
    if ((int)s.size() >= width) return s.substr(0, width);
    return s + string(width - (int)s.size(), ' ');
}

static string padLeft(int value, int width) {
    string s = to_string(value);
    if ((int)s.size() >= width) return s;
    return string(width - (int)s.size(), ' ') + s;
}

static string two(int n) {
    return (n < 10 ? "0" : "") + to_string(n);
}

static string formatTime(int minutes) {
    int day = minutes / MINUTES_PER_DAY + 1;
    int m = minutes % MINUTES_PER_DAY;
    return "D" + to_string(day) + " " + two(m / 60) + ":" + two(m % 60);
}

// ===========================================================
//  EVENT MENU (Module 2 grows here)
// ===========================================================
static void generateAction() {
    int n = generateEvents(1200);
    cout << "  Generated " << n << " simulated events.\n";
}

static void listEvents() {
    if (eventCount == 0) {
        cout << "  No events yet. Generate events first.\n";
        return;
    }
    cout << "  Events (page size 20, total " << eventCount << ")\n";
    cout << "  " << padRight("ID", 5) << padRight("Time", 9) << padRight("Type", 16)
         << padRight("Severity", 9) << padRight("Source", 15) << padRight("Destination", 15)
         << padRight("SrcDevice", 13) << padRight("DstDevice", 13) << "Service\n";
    cout << "  " << string(112, '-') << "\n";

    int i = 0;
    while (i < eventCount) {
        int end = i + 20;
        if (end > eventCount) end = eventCount;
        for (; i < end; i++) {
            const Event &e = events[i];
            cout << "  " << padRight(to_string(e.id), 5) << padRight(formatTime(e.time), 9)
                 << padRight(eventTypeName(e.type), 16) << padRight(severityName(e.severity), 9)
                 << padRight(e.srcIp, 15) << padRight(e.dstIp, 15)
                 << padRight(e.srcDevice, 13) << padRight(e.dstDevice, 13)
                 << e.service << "\n";
        }
        if (i < eventCount) {
            string line;
            cout << "  -- more events -- Enter=next page, q=stop: ";
            if (!getline(cin, line)) return;
            if (trim(line) == "q" || trim(line) == "Q") return;
        }
    }
}

static void eventSummary() {
    if (eventCount == 0) {
        cout << "  No events yet. Generate events first.\n";
        return;
    }
    int byType[EVENT_TYPE_COUNT] = {0};
    int bySev[5] = {0};
    for (int i = 0; i < eventCount; i++) {
        if (events[i].type >= 0 && events[i].type < EVENT_TYPE_COUNT)
            byType[events[i].type]++;
        if (events[i].severity >= 1 && events[i].severity <= 4)
            bySev[events[i].severity]++;
    }
    cout << "  Total events: " << eventCount << "\n";
    cout << "  By type:\n";
    for (int t = 0; t < EVENT_TYPE_COUNT; t++)
        cout << "    " << padRight(eventTypeName(t), 16) << byType[t] << "\n";
    cout << "  By severity:\n";
    for (int s = 1; s <= 4; s++)
        cout << "    " << padRight(severityName(s), 10) << bySev[s] << "\n";
    cout << "  Window: " << formatTime(0) << " to " << formatTime(MINUTES_PER_WEEK - 1) << "\n";
}

// ---------------- Module 2 actions ----------------
static void printEventHeader() {
    cout << "  " << padRight("ID", 5) << padRight("Time", 9) << padRight("Type", 16)
         << padRight("Severity", 9) << padRight("Source", 15) << padRight("Destination", 15)
         << padRight("SrcDevice", 13) << padRight("DstDevice", 13) << "Service\n";
    cout << "  " << string(112, '-') << "\n";
}

static void printEventLine(const Event &e) {
    cout << "  " << padRight(to_string(e.id), 5) << padRight(formatTime(e.time), 9)
         << padRight(eventTypeName(e.type), 16) << padRight(severityName(e.severity), 9)
         << padRight(e.srcIp, 15) << padRight(e.dstIp, 15)
         << padRight(e.srcDevice, 13) << padRight(e.dstDevice, 13)
         << e.service << "\n";
}

static void printIndexedEvents(const int idx[], int n, const string &title) {
    if (n == 0) { cout << "  " << title << ": no matching events.\n"; return; }
    cout << "  " << title << " (" << n << " events)\n";
    printEventHeader();
    int i = 0;
    while (i < n) {
        int end = i + 20;
        if (end > n) end = n;
        for (; i < end; i++) printEventLine(events[idx[i]]);
        if (i < n) {
            string line;
            cout << "  -- more events -- Enter=next page, q=stop: ";
            if (!getline(cin, line)) return;
            if (trim(line) == "q" || trim(line) == "Q") return;
        }
    }
}

static bool askTimeWindow(int &start, int &end) {
    int d1 = askInt("  Start day (1-7): ");
    int h1 = askInt("  Start hour (0-23): ");
    int d2 = askInt("  End day (1-7): ");
    int h2 = askInt("  End hour (0-23): ");
    if (d1 < 1 || d1 > 7 || h1 < 0 || h1 > 23 ||
        d2 < 1 || d2 > 7 || h2 < 0 || h2 > 23) {
        cout << "  Invalid day or hour.\n";
        return false;
    }
    start = (d1 - 1) * MINUTES_PER_DAY + h1 * 60;
    end = (d2 - 1) * MINUTES_PER_DAY + h2 * 60 + 59;
    if (start > end) { cout << "  Start of window is after its end.\n"; return false; }
    return true;
}

static void processQueueAction() {
    if (eventCount == 0) { cout << "  No events yet. Generate events first.\n"; return; }
    int pending = queueSize();
    if (pending == 0) { cout << "  Incoming queue is empty; all events are already indexed.\n"; return; }
    int done = processEventQueue();
    cout << "  Processed " << done << " queued events into the hash table and AVL time index.\n";
}

static void searchByIdAction() {
    if (eventCount == 0) { cout << "  No events yet.\n"; return; }
    int id = askInt("  Event ID: ");
    int idx = linearSearchEventById(id);
    if (idx == -1) { cout << "  No event with ID " << id << ".\n"; return; }
    cout << "  Found at array position " << idx << ":\n";
    printEventHeader();
    printEventLine(events[idx]);
}

static void searchIpAction() {
    string ip = readString("  IP address: ");
    if (hashEntryCount == 0) {
        cout << "  No events indexed yet. Run 'Process incoming event queue' first.\n";
        return;
    }
    HashEntry *e = hashFind(ip);
    if (!e) { cout << "  No indexed activity for " << ip << ".\n"; return; }
    int idx[MAX_EVENTS];
    int n = 0;
    for (EventPtr *p = e->events; p; p = p->next)
        if (n < MAX_EVENTS) idx[n++] = p->eventIndex;
    for (int i = 0; i < n / 2; i++) {          // stored newest first, show oldest first
        int tmp = idx[i]; idx[i] = idx[n - 1 - i]; idx[n - 1 - i] = tmp;
    }
    printIndexedEvents(idx, n, "Activity for " + ip + " (alerts linked: " + to_string(e->alertCount) + ")");
}

static void filterTimeAction() {
    if (eventCount == 0) { cout << "  No events yet.\n"; return; }
    int start, end;
    if (!askTimeWindow(start, end)) return;
    int lo = lowerBoundTime(start);
    int hi = upperBoundTime(end);
    if (hi > eventCount) hi = eventCount;
    int idx[MAX_EVENTS];
    int n = 0;
    for (int i = lo; i < hi; i++) idx[n++] = i;
    printIndexedEvents(idx, n, "Events from " + formatTime(start) + " to " + formatTime(end));
}

static void filterTypeAction() {
    if (eventCount == 0) { cout << "  No events yet.\n"; return; }
    cout << "  Types: 1 login_failed, 2 login_success, 3 connection, 4 service_access, 5 file_access\n";
    int t = askInt("  Type: ");
    if (t < 1 || t > 5) { cout << "  Invalid type.\n"; return; }
    int idx[MAX_EVENTS];
    int n = 0;
    for (int i = 0; i < eventCount; i++)
        if (events[i].type == t - 1) idx[n++] = i;
    printIndexedEvents(idx, n, string("Events of type ") + eventTypeName(t - 1));
}

static void filterSeverityAction() {
    if (eventCount == 0) { cout << "  No events yet.\n"; return; }
    cout << "  Severities: 1 Low, 2 Medium, 3 High, 4 Critical\n";
    int s = askInt("  Severity: ");
    if (s < 1 || s > 4) { cout << "  Invalid severity.\n"; return; }
    int idx[MAX_EVENTS];
    int n = 0;
    for (int i = 0; i < eventCount; i++)
        if (events[i].severity == s) idx[n++] = i;
    printIndexedEvents(idx, n, string("Events with severity ") + severityName(s));
}

static void hashStatsAction() {
    cout << "  Hash table: " << HASH_SIZE << " buckets, " << hashEntryCount
         << " IP entries, " << hashUsedBuckets() << " buckets used, longest chain "
         << hashMaxChainLength() << "\n";
    int shown = 0;
    for (int b = 0; b < HASH_SIZE; b++) {
        if (!hashTable[b]) continue;
        cout << "  [" << b << "] ";
        for (HashEntry *e = hashTable[b]; e; e = e->next) {
            int eventsOnIp = 0;
            for (EventPtr *p = e->events; p; p = p->next) eventsOnIp++;
            cout << e->key << " (" << eventsOnIp << " events)";
            if (e->next) cout << " -> ";
        }
        cout << "\n";
        shown++;
    }
    if (shown == 0) cout << "  All buckets are empty. Process the event queue first.\n";
}

static void avlSummaryAction() {
    if (!avlRoot) {
        cout << "  AVL tree is empty. Process the event queue first.\n";
        return;
    }
    cout << "  AVL nodes (distinct timestamps): " << avlNodeCount() << "\n";
    cout << "  AVL height: " << avlHeight(avlRoot) << " (a leaf has height 0)\n";
    cout << "  Root timestamp: " << formatTime(avlRoot->time)
         << ", balance factor: " << avlBalance(avlRoot) << "\n";
    cout << "  Same-timestamp events share one node and are kept in a linked list.\n";
}

static void avlDeleteAction() {
    if (!avlRoot) { cout << "  AVL tree is empty.\n"; return; }
    int id = askInt("  Event ID to remove from the time index: ");
    int idx = linearSearchEventById(id);
    if (idx == -1) { cout << "  Event ID not found.\n"; return; }
    int time = events[idx].time;
    if (avlRemove(time, idx))
        cout << "  Removed event " << id << " from AVL node " << formatTime(time)
             << " (the node stays if other events share that timestamp).\n";
    else cout << "  Event " << id << " was not in the time index.\n";
}

static void avlWindowAction() {
    if (!avlRoot) { cout << "  AVL tree is empty. Process the event queue first.\n"; return; }
    int start, end;
    if (!askTimeWindow(start, end)) return;
    int idx[MAX_EVENTS];
    int n = avlRange(start, end, idx);
    printIndexedEvents(idx, n, "AVL in-order events from " + formatTime(start) + " to " + formatTime(end));
}

// ---------------- doubly linked list (watched events) ----------------
static int dllAskEventIndex(const string &prompt) {
    int id = askInt(prompt);
    int idx = linearSearchEventById(id);
    if (idx == -1) cout << "  No event with ID " << id << ".\n";
    return idx;
}

static void dllShowAction(bool forward) {
    if (dllCount == 0) { cout << "  The watch list is empty.\n"; return; }
    int idx[MAX_EVENTS];
    int n = forward ? dllForward(idx) : dllBackward(idx);
    cout << "  Doubly linked list (" << (forward ? "head -> tail" : "tail -> head")
         << ", " << n << " events)\n";
    printEventHeader();
    for (int i = 0; i < n; i++) printEventLine(events[idx[i]]);
}

static void dllInsertFrontAction() {
    if (eventCount == 0) { cout << "  No events yet. Generate events first.\n"; return; }
    int idx = dllAskEventIndex("  Event ID to watch at the front: ");
    if (idx == -1) return;
    if (dllInsertFront(idx)) cout << "  Inserted event " << events[idx].id << " at the front.\n";
    else cout << "  Event is already in the watch list.\n";
}

static void dllInsertBackAction() {
    if (eventCount == 0) { cout << "  No events yet. Generate events first.\n"; return; }
    int idx = dllAskEventIndex("  Event ID to watch at the back: ");
    if (idx == -1) return;
    if (dllInsertBack(idx)) cout << "  Inserted event " << events[idx].id << " at the back.\n";
    else cout << "  Event is already in the watch list.\n";
}

static void dllInsertAfterAction() {
    if (dllCount == 0) { cout << "  The watch list is empty.\n"; return; }
    int target = askInt("  Insert after event ID: ");
    int idx = dllAskEventIndex("  New event ID: ");
    if (idx == -1) return;
    if (dllInsertAfter(target, idx)) cout << "  Inserted event " << events[idx].id << " after " << target << ".\n";
    else cout << "  Target not found or event already watched.\n";
}

static void dllInsertBeforeAction() {
    if (dllCount == 0) { cout << "  The watch list is empty.\n"; return; }
    int target = askInt("  Insert before event ID: ");
    int idx = dllAskEventIndex("  New event ID: ");
    if (idx == -1) return;
    if (dllInsertBefore(target, idx)) cout << "  Inserted event " << events[idx].id << " before " << target << ".\n";
    else cout << "  Target not found or event already watched.\n";
}

static void dllDeleteAction() {
    if (dllCount == 0) { cout << "  The watch list is empty.\n"; return; }
    int id = askInt("  Event ID to remove: ");
    if (dllDeleteByEventId(id)) cout << "  Removed event " << id << " from the watch list.\n";
    else cout << "  Event " << id << " is not in the watch list.\n";
}

static void dllSearchAction() {
    if (dllCount == 0) { cout << "  The watch list is empty.\n"; return; }
    int id = askInt("  Event ID to search: ");
    DNode *node = dllFindByEventId(id);
    if (!node) { cout << "  Event " << id << " is not in the watch list.\n"; return; }
    int fromHead = 1, fromTail = 1;
    for (DNode *p = dllHead; p && p != node; p = p->next) fromHead++;
    for (DNode *p = dllTail; p && p != node; p = p->prev) fromTail++;
    cout << "  Found event " << id << " at position " << fromHead << " from the head and "
         << fromTail << " from the tail.\n";
    printEventHeader();
    printEventLine(events[node->eventIndex]);
}

static void dllClearAction() {
    int removed = dllCount;
    dllClear();
    cout << "  Cleared " << removed << " watched event(s).\n";
}

static void dllMenu() {
    bool back = false;
    while (!back) {
        cout << "\n--- Doubly Linked List Menu (watched events: " << dllCount << ") ---\n";
        cout << "1. Insert event at the front\n";
        cout << "2. Insert event at the back\n";
        cout << "3. Insert event after a given event ID\n";
        cout << "4. Insert event before a given event ID\n";
        cout << "5. Delete event by ID\n";
        cout << "6. Search event by ID (position from both ends)\n";
        cout << "7. Display forward (head -> tail)\n";
        cout << "8. Display backward (tail -> head)\n";
        cout << "9. Clear the list\n";
        cout << "0. Back\n";
        int choice;
        if (!readInt("Choice: ", choice)) {
            if (cin.eof()) return;             // input closed: leave the menu
            continue;
        }
        switch (choice) {
            case 1: dllInsertFrontAction(); break;
            case 2: dllInsertBackAction(); break;
            case 3: dllInsertAfterAction(); break;
            case 4: dllInsertBeforeAction(); break;
            case 5: dllDeleteAction(); break;
            case 6: dllSearchAction(); break;
            case 7: dllShowAction(true); break;
            case 8: dllShowAction(false); break;
            case 9: dllClearAction(); break;
            case 0: back = true; break;
            default: cout << "  Invalid option.\n";
        }
    }
}

static void eventMenu() {
    bool back = false;
    while (!back) {
        cout << "\n--- Events Menu (Module 2) ---\n";
        cout << "1. Generate 1,200 simulated events\n";
        cout << "2. Process incoming event queue (" << queueSize() << " pending)\n";
        cout << "3. List events (chronological)\n";
        cout << "4. Event summary\n";
        cout << "5. Search event by ID (linear search)\n";
        cout << "6. Search all activity for an IP (hash table)\n";
        cout << "7. Filter by time window (binary search + scan)\n";
        cout << "8. Filter by event type\n";
        cout << "9. Filter by severity\n";
        cout << "10. Show hash table / collision chains\n";
        cout << "11. AVL time-index summary\n";
        cout << "12. Remove an event from the AVL time index\n";
        cout << "13. Events in a time window via AVL (in-order)\n";
        cout << "14. Doubly linked list of watched events\n";
        cout << "0. Back\n";
        int choice;
        if (!readInt("Choice: ", choice)) continue;
        switch (choice) {
            case 1: generateAction(); break;
            case 2: processQueueAction(); break;
            case 3: listEvents(); break;
            case 4: eventSummary(); break;
            case 5: searchByIdAction(); break;
            case 6: searchIpAction(); break;
            case 7: filterTimeAction(); break;
            case 8: filterTypeAction(); break;
            case 9: filterSeverityAction(); break;
            case 10: hashStatsAction(); break;
            case 11: avlSummaryAction(); break;
            case 12: avlDeleteAction(); break;
            case 13: avlWindowAction(); break;
            case 14: dllMenu(); break;
            case 0: back = true; break;
            default: cout << "  Invalid option.\n";
        }
    }
}

// ===========================================================
//  TOPOLOGY MENU (Module 1)
// ===========================================================
static void showDevices() {
    if (deviceCount == 0) { cout << "  No devices registered.\n"; return; }
    cout << "  " << padRight("Idx", 4) << padRight("Device ID", 15) << padRight("Type", 13)
         << padRight("IP Address", 15) << padRight("Status", 8) << "Links\n";
    cout << "  " << string(68, '-') << "\n";
    for (int i = 0; i < deviceCount; i++) {
        int links = 0;
        for (AdjNode *n = devices[i].head; n; n = n->next) links++;
        cout << "  " << padRight(to_string(i), 4) << padRight(devices[i].id, 15)
             << padRight(deviceTypeName(devices[i].type), 13)
             << padRight(devices[i].ip, 15)
             << padRight(devices[i].online ? "ONLINE" : "OFFLINE", 8) << links << "\n";
    }
}

static void showLinks() {
    if (deviceCount == 0) { cout << "  No devices registered.\n"; return; }
    int shown = 0;
    cout << "  " << padRight("Link", 34) << padRight("Latency", 9) << "State\n";
    cout << "  " << string(54, '-') << "\n";
    for (int i = 0; i < deviceCount; i++) {
        for (AdjNode *n = devices[i].head; n; n = n->next) {
            if (i < n->to) {
                string name = devices[i].id + " <-> " + devices[n->to].id;
                cout << "  " << padRight(name, 34)
                     << padRight(to_string(n->latency) + " ms", 9)
                     << (n->active ? "UP" : "CUT") << "\n";
                shown++;
            }
        }
    }
    if (shown == 0) cout << "  No links.\n";
}

static void addDeviceAction() {
    string id = readString("  Device ID: ");
    string ip = readString("  IP address: ");
    cout << "  Type: 1 Router, 2 Switch, 3 Workstation, 4 Server\n";
    int t = askInt("  Type: ");
    if (t < 1 || t > 4) { cout << "  Invalid device type.\n"; return; }
    int idx = addDevice(id, ip, t - 1);
    if (idx == -1) cout << "  Could not add device (duplicate ID/IP, empty field, or table full).\n";
    else cout << "  Added " << id << " as " << deviceTypeName(t - 1) << ".\n";
}

static void removeDeviceAction() {
    string id = readString("  Device ID to remove: ");
    if (removeDevice(id)) cout << "  Device and its links removed.\n";
    else cout << "  Device not found.\n";
}

static void addLinkAction() {
    string a = readString("  First device ID: ");
    string b = readString("  Second device ID: ");
    int latency = askInt("  Link latency (ms, > 0): ");
    if (addLink(a, b, latency)) cout << "  Link added.\n";
    else cout << "  Could not add link (unknown device, duplicate link, self-link, or bad latency).\n";
}

static void removeLinkAction() {
    string a = readString("  First device ID: ");
    string b = readString("  Second device ID: ");
    if (removeLink(a, b)) cout << "  Link removed.\n";
    else cout << "  Link not found.\n";
}

static void toggleDeviceAction() {
    string id = readString("  Device ID: ");
    int idx = findDevice(id);
    if (idx == -1) { cout << "  Device not found.\n"; return; }
    setDeviceOnline(idx, !devices[idx].online);
    cout << "  " << id << " is now " << (devices[idx].online ? "ONLINE" : "OFFLINE (simulated failure)") << ".\n";
}

static void toggleLinkAction() {
    string a = readString("  First device ID: ");
    string b = readString("  Second device ID: ");
    int op = askInt("  1 = cut link, 2 = restore link: ");
    if (op != 1 && op != 2) { cout << "  Invalid option.\n"; return; }
    if (setLinkActive(a, b, op == 2)) cout << "  Link " << (op == 1 ? "cut" : "restored") << ".\n";
    else cout << "  Link not found.\n";
}

static void bfsAction() {
    string id = readString("  Source device ID: ");
    int src = findDevice(id);
    if (src == -1) { cout << "  Device not found.\n"; return; }
    int hops[MAX_DEVICES], parent[MAX_DEVICES], order[MAX_DEVICES];
    int count = graphBfs(src, hops, parent, order);
    if (count == 0) { cout << "  Source device is offline; nothing reachable.\n"; return; }
    cout << "  BFS visit order: ";
    for (int i = 0; i < count; i++) cout << devices[order[i]].id << (i + 1 < count ? " -> " : "\n");
    cout << "  " << padRight("Device", 15) << "Hops\n";
    for (int i = 0; i < count; i++)
        cout << "  " << padRight(devices[order[i]].id, 15) << hops[order[i]] << "\n";
    if (count < onlineDeviceCount())
        cout << "  " << (onlineDeviceCount() - count) << " online device(s) not reachable from " << id << ".\n";
}

static void dfsAction() {
    string id = readString("  Source device ID: ");
    int src = findDevice(id);
    if (src == -1) { cout << "  Device not found.\n"; return; }
    int order[MAX_DEVICES], parent[MAX_DEVICES];
    int count = graphDfs(src, order, parent);
    if (count == 0) { cout << "  Source device is offline; nothing reachable.\n"; return; }
    cout << "  DFS visit order: ";
    for (int i = 0; i < count; i++) cout << devices[order[i]].id << (i + 1 < count ? " -> " : "\n");
    if (count < onlineDeviceCount())
        cout << "  " << (onlineDeviceCount() - count) << " online device(s) not reachable from " << id << ".\n";
}

static void dijkstraAction() {
    string a = readString("  Source device ID: ");
    string b = readString("  Destination device ID: ");
    int src = findDevice(a), dst = findDevice(b);
    if (src == -1 || dst == -1) { cout << "  Device not found.\n"; return; }
    int dist[MAX_DEVICES], parent[MAX_DEVICES], order[MAX_DEVICES];
    int count = graphDijkstra(src, dist, parent, order);
    if (count == 0) { cout << "  Source device is offline.\n"; return; }
    cout << "  " << padRight("Device", 15) << "Latency\n";
    for (int i = 0; i < count; i++)
        cout << "  " << padRight(devices[order[i]].id, 15)
             << (dist[order[i]] == -1 ? "-" : to_string(dist[order[i]]) + " ms") << "\n";
    if (dist[dst] == -1) {
        cout << "  No active path from " << a << " to " << b << ".\n";
    } else {
        cout << "  Shortest path (" << dist[dst] << " ms): " << buildPath(src, dst, parent) << "\n";
    }
}

static void primAction() {
    string id = readString("  Start device ID: ");
    int start = findDevice(id);
    if (start == -1) { cout << "  Device not found.\n"; return; }
    if (!devices[start].online) { cout << "  Start device is offline.\n"; return; }
    int u[MAX_DEVICES], v[MAX_DEVICES], w[MAX_DEVICES];
    int edges = graphPrim(start, u, v, w);
    int total = 0;
    cout << "  Prim minimum-latency tree:\n";
    for (int i = 0; i < edges; i++) {
        cout << "    " << padRight(devices[u[i]].id, 15) << " - "
             << padRight(devices[v[i]].id, 15) << w[i] << " ms\n";
        total += w[i];
    }
    int need = onlineDeviceCount() - 1;
    if (edges < need) {
        cout << "  Network is disconnected: tree covers " << edges + 1 << " of "
             << onlineDeviceCount() << " online devices. Total shown: " << total << " ms\n";
    } else {
        cout << "  Total tree latency: " << total << " ms (" << edges << " links)\n";
    }
}

static void connectivityAction() {
    string id = readString("  Root device ID: ");
    int src = findDevice(id);
    if (src == -1) { cout << "  Device not found.\n"; return; }
    int hops[MAX_DEVICES], parent[MAX_DEVICES], order[MAX_DEVICES];
    int count = graphBfs(src, hops, parent, order);
    bool seen[MAX_DEVICES] = {false};
    for (int i = 0; i < count; i++) seen[order[i]] = true;
    cout << "  Connected to " << id << " (" << count << "): ";
    if (count == 0) cout << "none";
    for (int i = 0; i < count; i++) cout << devices[order[i]].id << (i + 1 < count ? ", " : "");
    cout << "\n  Disconnected from " << id << ": ";
    int disc = 0;
    for (int i = 0; i < deviceCount; i++) {
        if (!seen[i]) {
            cout << devices[i].id << (devices[i].online ? "" : " (offline)") << ", ";
            disc++;
        }
    }
    if (disc == 0) cout << "none";
    cout << "\n";
}

static void topologyMenu() {
    bool back = false;
    while (!back) {
        cout << "\n--- Network Topology Menu ---\n";
        cout << "1. Display devices\n";
        cout << "2. Display links\n";
        cout << "3. Add device\n";
        cout << "4. Remove device\n";
        cout << "5. Add link\n";
        cout << "6. Remove link\n";
        cout << "7. Simulate device failure / restore\n";
        cout << "8. Simulate link cut / restore\n";
        cout << "9. BFS traversal\n";
        cout << "10. DFS traversal\n";
        cout << "11. Dijkstra shortest path\n";
        cout << "12. Prim minimum spanning tree\n";
        cout << "13. Connected / disconnected devices\n";
        cout << "0. Back\n";
        int choice;
        if (!readInt("Choice: ", choice)) continue;
        switch (choice) {
            case 1: showDevices(); break;
            case 2: showLinks(); break;
            case 3: addDeviceAction(); break;
            case 4: removeDeviceAction(); break;
            case 5: addLinkAction(); break;
            case 6: removeLinkAction(); break;
            case 7: toggleDeviceAction(); break;
            case 8: toggleLinkAction(); break;
            case 9: bfsAction(); break;
            case 10: dfsAction(); break;
            case 11: dijkstraAction(); break;
            case 12: primAction(); break;
            case 13: connectivityAction(); break;
            case 0: back = true; break;
            default: cout << "  Invalid option.\n";
        }
    }
}

// ===========================================================
//  DETECTION MENU (Module 3) AND ALERTS MENU (Module 4)
// ===========================================================
static string analystLabel(int idx) {
    if (idx < 0 || idx >= MAX_ANALYSTS) return "unassigned";
    return analysts[idx];
}

static string ruleLabel(int ruleId) {
    if (ruleId >= 1 && ruleId <= RULE_COUNT) return rules[ruleId - 1].name;
    return "Unknown rule";
}

static void printAlertHeader() {
    cout << "  " << padRight("ID", 4) << padRight("Severity", 9) << padRight("Rule", 36)
         << padRight("Source IP", 15) << padRight("Event", 7) << padRight("Time", 9)
         << padRight("Status", 14) << "Analyst\n";
    cout << "  " << string(116, '-') << "\n";
}

static void printAlertLine(const Alert &a) {
    cout << "  " << padRight(to_string(a.id), 4) << padRight(severityName(a.severity), 9)
         << padRight(ruleLabel(a.ruleId), 36) << padRight(a.srcIp, 15)
         << padRight(to_string(a.eventId), 7) << padRight(formatTime(a.time), 9)
         << padRight(alertStatusName(a.status), 14) << analystLabel(a.analyst) << "\n";
}

static void listRulesAction() {
    cout << "  Detection rules (" << RULE_COUNT << "):\n";
    for (int r = 0; r < RULE_COUNT; r++) {
        cout << "  " << padRight(rules[r].name, 36) << padRight(severityName(rules[r].severity), 9)
             << (rules[r].enabled ? "enabled" : "disabled") << "\n";
        cout << "      " << rules[r].description << "\n";
        if (rules[r].threshold > 0)
            cout << "      threshold: " << rules[r].threshold << " events in "
                 << rules[r].window << " minutes\n";
    }
    cout << "  Duplicate suppression interval: " << duplicateInterval << " minutes\n";
}

static void showIndicatorsAction() {
    cout << "  Suspicious IP / prefix indicators stored in the trie:\n";
    for (int i = 0; i < suspiciousCount; i++) cout << "    " << suspiciousList[i] << "\n";
    if (suspiciousCount == 0) cout << "    none\n";
    cout << "  Trie keys: " << trieKeyCount(suspiciousTrie) << ", trie nodes: "
         << trieNodeCount(suspiciousTrie) << "\n";
}

static void addIndicatorAction() {
    string ind = readString("  Suspicious IP or prefix (digits, dot, colon): ");
    if (addSuspiciousIndicator(ind) >= 0) cout << "  Indicator added to the suspicious trie.\n";
    else cout << "  Could not add indicator (duplicate, invalid character, or list full).\n";
}

static void removeIndicatorAction() {
    string ind = readString("  Indicator to remove: ");
    if (removeSuspiciousIndicator(ind)) cout << "  Indicator removed and trie pruned.\n";
    else cout << "  Indicator not found.\n";
}

static void configureRuleAction() {
    listRulesAction();
    int id = askInt("  Rule number to configure (1-6): ");
    if (id < 1 || id > RULE_COUNT) { cout << "  Invalid rule number.\n"; return; }
    int idx = id - 1;
    int op = askInt("  1 = toggle enabled, 2 = change threshold/window, 0 = cancel: ");
    if (op == 0) return;
    if (op == 1) {
        rules[idx].enabled = !rules[idx].enabled;
        cout << "  " << rules[idx].name << " is now " << (rules[idx].enabled ? "enabled" : "disabled") << ".\n";
    } else if (op == 2) {
        if (rules[idx].threshold == 0) {
            cout << "  This rule triggers on a single event; it has no threshold or window.\n";
            return;
        }
        int threshold = askInt("  New threshold (events): ");
        int window = askInt("  New window (minutes): ");
        if (threshold < 1 || threshold > MAX_EVENTS || window < 1 || window > MINUTES_PER_WEEK) {
            cout << "  Invalid threshold or window.\n";
            return;
        }
        rules[idx].threshold = threshold;
        rules[idx].window = window;
        cout << "  Updated: " << threshold << " events in " << window << " minutes.\n";
    } else {
        cout << "  Invalid option.\n";
    }
}

static void duplicateIntervalAction() {
    int value = askInt("  Duplicate suppression interval in minutes (0-1440): ");
    if (value < 0 || value > 1440) { cout << "  Invalid interval.\n"; return; }
    duplicateInterval = value;
    cout << "  Duplicate alerts from the same rule and IP within " << value
         << " minute(s) are suppressed.\n";
}

static void runDetectionAction() {
    if (eventCount == 0) { cout << "  No events yet. Generate events first.\n"; return; }
    int created = runDetection();
    cout << "  Detection finished using the enabled transparent rules.\n";
    cout << "  Alerts created: " << created << ", duplicates suppressed: "
         << suppressedAlertCount << "\n";
    int sev[5];
    alertSeverityCounts(sev);
    cout << "  By severity: Low " << sev[SEV_LOW] << ", Medium " << sev[SEV_MEDIUM]
         << ", High " << sev[SEV_HIGH] << ", Critical " << sev[SEV_CRITICAL] << "\n";
    int rc[RULE_COUNT];
    alertRuleCounts(rc);
    for (int r = 0; r < RULE_COUNT; r++)
        cout << "    " << padRight(rules[r].name, 36) << rc[r] << "\n";
}

static void detectionMenu() {
    bool back = false;
    while (!back) {
        cout << "\n--- Suspicious Activity Detection Menu (Module 3) ---\n";
        cout << "1. Show rules and thresholds\n";
        cout << "2. Show suspicious IP / prefix indicators (trie)\n";
        cout << "3. Add suspicious indicator\n";
        cout << "4. Remove suspicious indicator\n";
        cout << "5. Configure a rule (enable, threshold, window)\n";
        cout << "6. Configure duplicate suppression interval\n";
        cout << "7. Run detection on all indexed events\n";
        cout << "8. Restore default rules and indicators (clears alerts)\n";
        cout << "0. Back\n";
        int choice;
        if (!readInt("Choice: ", choice)) continue;
        switch (choice) {
            case 1: listRulesAction(); break;
            case 2: showIndicatorsAction(); break;
            case 3: addIndicatorAction(); break;
            case 4: removeIndicatorAction(); break;
            case 5: configureRuleAction(); break;
            case 6: duplicateIntervalAction(); break;
            case 7: runDetectionAction(); break;
            case 8:
                initDetection();
                cout << "  Default rules, indicators and analyst ring restored; alerts cleared.\n";
                break;
            case 0: back = true; break;
            default: cout << "  Invalid option.\n";
        }
    }
}

static void alertsSummaryAction() {
    if (alertCount == 0) { cout << "  No alerts. Run detection first.\n"; return; }
    int statusCount[4] = {0};
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].status >= 0 && alerts[i].status <= 3) statusCount[alerts[i].status]++;
    cout << "  Alerts: " << alertCount << ", suppressed duplicates: " << suppressedAlertCount << "\n";
    for (int s = 0; s < 4; s++)
        cout << "    " << padRight(alertStatusName(s), 14) << statusCount[s] << "\n";
    int sev[5];
    alertSeverityCounts(sev);
    cout << "  By severity: Low " << sev[SEV_LOW] << ", Medium " << sev[SEV_MEDIUM]
         << ", High " << sev[SEV_HIGH] << ", Critical " << sev[SEV_CRITICAL] << "\n";
    cout << "  Priority queue holds " << alertHeapSize() << " open alert(s).\n";
}

static void listAlertsByIdAction() {
    if (alertCount == 0) { cout << "  No alerts. Run detection first.\n"; return; }
    printAlertHeader();
    for (int i = 0; i < alertCount; i++) printAlertLine(alerts[i]);
}

static void listAlertsBySeverityAction() {
    if (alertCount == 0) { cout << "  No alerts. Run detection first.\n"; return; }
    int idx[MAX_ALERTS];
    int n = sortedAlertsBySeverity(idx);
    cout << "  Alerts sorted by severity using insertion sort:\n";
    printAlertHeader();
    for (int i = 0; i < n; i++) printAlertLine(alerts[idx[i]]);
}

static void peekAlertQueueAction() {
    if (alertHeapSize() == 0) { cout << "  Priority queue is empty.\n"; return; }
    int idx = alertHeapPeek();
    cout << "  Next alert to process (priority queue top):\n";
    printAlertHeader();
    if (idx >= 0 && idx < alertCount) printAlertLine(alerts[idx]);
}

static void processNextAlertAction() {
    int idx = processNextAlert();
    if (idx < 0) { cout << "  No Open alerts in the priority queue.\n"; return; }
    cout << "  Processed highest-priority alert and assigned the next analyst:\n";
    printAlertHeader();
    printAlertLine(alerts[idx]);
    cout << "  Simulated analyst: " << analystLabel(alerts[idx].analyst)
         << " | priority queue now holds " << alertHeapSize() << " open alert(s).\n";
}

static void updateAlertStatusAction() {
    if (alertCount == 0) { cout << "  No alerts. Run detection first.\n"; return; }
    int id = askInt("  Alert ID: ");
    int idx = alertIndexById(id);
    if (idx < 0) { cout << "  Alert not found.\n"; return; }
    cout << "  Alert " << id << " is currently " << alertStatusName(alerts[idx].status) << ".\n";
    cout << "  New status: 0 Open, 1 Investigating, 2 Resolved, 3 False Positive\n";
    int st = askInt("  New status: ");
    if (st < 0 || st > 3) { cout << "  Invalid status.\n"; return; }
    if (!updateAlertStatus(idx, st)) { cout << "  Status was not changed.\n"; return; }
    cout << "  Alert " << id << " is now " << alertStatusName(alerts[idx].status);
    if (alerts[idx].resolvedTime >= 0)
        cout << " at simulated minute " << alerts[idx].resolvedTime;
    cout << ". History entry pushed on the investigation stack.\n";
}

static void undoAlertAction() {
    if (undoLastAlertAction()) cout << "  Last alert action undone (status and analyst restored).\n";
    else cout << "  Nothing to undo (history stack is empty).\n";
}

static void showHistoryAction() {
    if (!historyTop) { cout << "  Investigation history stack is empty.\n"; return; }
    cout << "  Investigation history stack (" << historyCount << " entries, top first):\n";
    for (HistoryNode *p = historyTop; p; p = p->next) {
        cout << "    [" << p->time << "] " << p->action << " | alert #" << p->alertId
             << " | " << alertStatusName(p->oldStatus) << " -> " << alertStatusName(p->newStatus)
             << " | analyst " << analystLabel(p->oldAnalyst) << " -> " << analystLabel(p->newAnalyst) << "\n";
    }
}

static void escalationAction() {
    if (alertCount == 0) { cout << "  No alerts. Run detection first.\n"; return; }
    int unresolved = 0, escalations = 0;
    cout << "  Unresolved alerts (Open or Investigating):\n";
    printAlertHeader();
    for (int i = 0; i < alertCount; i++) {
        if (alerts[i].status == ALERT_OPEN || alerts[i].status == ALERT_INVESTIGATING) {
            printAlertLine(alerts[i]);
            unresolved++;
        }
    }
    if (unresolved == 0) { cout << "  No unresolved alerts.\n"; return; }
    for (int i = 0; i < alertCount; i++) {
        if (alerts[i].status != ALERT_OPEN && alerts[i].status != ALERT_INVESTIGATING) continue;
        if (alerts[i].severity >= SEV_HIGH) {
            escalations++;
            cout << "  >>> ESCALATION NOTIFICATION: alert #" << alerts[i].id << " ["
                 << severityName(alerts[i].severity) << "] from " << alerts[i].srcIp
                 << " (" << ruleLabel(alerts[i].ruleId) << ") is unresolved";
            if (alerts[i].analyst < 0) cout << " and unassigned";
            else cout << " and assigned to " << analystLabel(alerts[i].analyst);
            cout << ".\n";
        }
    }
    cout << "  " << unresolved << " unresolved alert(s), " << escalations
         << " simulated escalation notification(s).\n";
}

static void alertsMenu() {
    bool back = false;
    while (!back) {
        cout << "\n--- Alert Management Menu (Module 4) ---\n";
        cout << "1. Alert summary (status, severity, open queue size)\n";
        cout << "2. Peek next alert in priority queue\n";
        cout << "3. Process next alert (pop priority queue, assign analyst)\n";
        cout << "4. List all alerts (ID order)\n";
        cout << "5. List alerts by severity (insertion sort)\n";
        cout << "6. Update alert status (Open/Investigating/Resolved/False Positive)\n";
        cout << "7. Undo last alert action (history stack)\n";
        cout << "8. Show investigation history stack\n";
        cout << "9. Unresolved alerts and escalation notifications\n";
        cout << "0. Back\n";
        int choice;
        if (!readInt("Choice: ", choice)) continue;
        switch (choice) {
            case 1: alertsSummaryAction(); break;
            case 2: peekAlertQueueAction(); break;
            case 3: processNextAlertAction(); break;
            case 4: listAlertsByIdAction(); break;
            case 5: listAlertsBySeverityAction(); break;
            case 6: updateAlertStatusAction(); break;
            case 7: undoAlertAction(); break;
            case 8: showHistoryAction(); break;
            case 9: escalationAction(); break;
            case 0: back = true; break;
            default: cout << "  Invalid option.\n";
        }
    }
}

// ===========================================================
//  INVESTIGATION MENU (Module 5) AND ANALYTICS MENU (Module 6)
// ===========================================================
static int findDeviceOrIp(const string &text) {
    int idx = findDevice(text);
    if (idx == -1) idx = findDeviceByIp(text);
    return idx;
}

static void printPathTrace(const string &a, const string &b) {
    int src = findDeviceOrIp(a), dst = findDeviceOrIp(b);
    if (src == -1) { cout << "  Device not found: " << a << "\n"; return; }
    if (dst == -1) { cout << "  Device not found: " << b << "\n"; return; }
    int dist[MAX_DEVICES], parent[MAX_DEVICES], order[MAX_DEVICES];
    int count = graphDijkstra(src, dist, parent, order);
    if (count == 0) { cout << "  Source device is offline.\n"; return; }
    if (dist[dst] == -1) {
        cout << "  No active path from " << devices[src].id << " to " << devices[dst].id << ".\n";
        return;
    }
    cout << "  Path: " << buildPath(src, dst, parent) << " (" << dist[dst] << " ms)\n";
}

static void prefixSearchAction() {
    if (!ipTrie) { cout << "  Observed-IP trie is empty. Process the event queue first.\n"; return; }
    string prefix = readString("  IP prefix (for example 10.0.1. or 203.0.113.): ");
    if (prefix.empty()) { cout << "  Empty prefix.\n"; return; }
    string matches[64];
    int n = triePrefixSearch(ipTrie, prefix, matches, 64);
    if (n == 0) { cout << "  No observed IP starts with '" << prefix << "'.\n"; return; }
    cout << "  Prefix '" << prefix << "' matched " << n << " IP address(es) in the trie:\n";
    for (int i = 0; i < n; i++) {
        HashEntry *e = hashFind(matches[i]);
        int eventsOnIp = 0;
        if (e) for (EventPtr *p = e->events; p; p = p->next) eventsOnIp++;
        cout << "    " << padRight(matches[i], 16) << "events: " << padRight(to_string(eventsOnIp), 7)
             << "alerts: " << (e ? e->alertCount : 0) << "\n";
    }
}

static void deviceNeighborsAction() {
    string id = readString("  Device ID: ");
    int idx = findDevice(id);
    if (idx == -1) { cout << "  Device not found.\n"; return; }
    cout << "  Devices linked to " << devices[idx].id << " (adjacency list):\n";
    int links = 0;
    for (AdjNode *n = devices[idx].head; n; n = n->next) {
        const Device &d = devices[n->to];
        cout << "    " << padRight(d.id, 15) << padRight(deviceTypeName(d.type), 13)
             << padRight(d.ip, 15) << padRight(to_string(n->latency) + " ms", 8)
             << (n->active ? "link UP" : "link CUT") << ", "
             << (d.online ? "neighbor ONLINE" : "neighbor OFFLINE") << "\n";
        links++;
    }
    if (links == 0) cout << "    none\n";
    int involved = 0;
    for (int i = 0; i < eventCount; i++)
        if (events[i].srcDevice == id || events[i].dstDevice == id) involved++;
    cout << "  Events where this device is source or destination: " << involved << "\n";
}

static void compareDeviceVolumesAction() {
    RankItem dev[MAX_DEVICES];
    int n = rankDeviceVolumes(dev);
    if (n == 0) { cout << "  No devices.\n"; return; }
    cout << "  Device event volume (quick sort, highest first):\n";
    for (int i = 0; i < n; i++)
        cout << "    " << padRight(to_string(i + 1), 4) << padRight(dev[i].name, 16) << dev[i].score << "\n";
}

static void incidentReportAction() {
    string ip = readString("  IP address for the incident report: ");
    if (ip.empty()) { cout << "  Empty IP.\n"; return; }
    string fileName;
    if (!writeIncidentReport(ip, fileName)) { cout << "  Could not write incident report.\n"; return; }
    int idx[MAX_EVENTS];
    int n = collectEventsForIp(ip, idx);
    int linked = 0;
    for (int i = 0; i < alertCount; i++) if (alerts[i].srcIp == ip) linked++;
    cout << "  Incident report saved to " << fileName << " (" << n << " events, "
         << linked << " alerts linked).\n";
}

static void investigationMenu() {
    bool back = false;
    while (!back) {
        cout << "\n--- Network Investigation Menu (Module 5) ---\n";
        cout << "1. Search all activity for an IP (hash table)\n";
        cout << "2. Search IP addresses by prefix (trie)\n";
        cout << "3. Devices linked to a selected device (adjacency list)\n";
        cout << "4. Trace communication path between two devices (Dijkstra)\n";
        cout << "5. Chronological suspicious events (AVL in-order)\n";
        cout << "6. Compare event volume across devices (quick sort)\n";
        cout << "7. Generate incident investigation report (text file)\n";
        cout << "0. Back\n";
        int choice;
        if (!readInt("Choice: ", choice)) continue;
        switch (choice) {
            case 1: searchIpAction(); break;
            case 2: prefixSearchAction(); break;
            case 3: deviceNeighborsAction(); break;
            case 4: {
                string a = readString("  Source device ID or IP: ");
                string b = readString("  Destination device ID or IP: ");
                printPathTrace(a, b);
                break;
            }
            case 5: {
                if (!avlRoot) { cout << "  AVL time index is empty. Process the event queue first.\n"; break; }
                int idx[MAX_EVENTS];
                int n = collectSuspiciousTimeline(idx);
                printIndexedEvents(idx, n, "Chronological suspicious events (AVL in-order)");
                break;
            }
            case 6: compareDeviceVolumesAction(); break;
            case 7: incidentReportAction(); break;
            case 0: back = true; break;
            default: cout << "  Invalid option.\n";
        }
    }
}

static void topIpsAction() {
    RankItem top[10];
    int n = topAlertIps(top, 10);
    if (n == 0) { cout << "  No alerts yet. Run detection first.\n"; return; }
    cout << "  Top " << n << " alert-generating IP addresses (max heap):\n";
    cout << "  " << padRight("Rank", 6) << padRight("Source IP", 17) << "Alerts\n";
    for (int i = 0; i < n; i++)
        cout << "  " << padRight(to_string(i + 1), 6) << padRight(top[i].name, 17) << top[i].score << "\n";
}

static void alertsBySeverityAction() {
    int sev[5];
    alertSeverityCounts(sev);
    if (alertCount == 0) { cout << "  No alerts yet. Run detection first.\n"; return; }
    cout << "  Total alerts: " << alertCount << "\n";
    for (int s = 1; s <= 4; s++)
        cout << "    " << padRight(severityName(s), 10) << sev[s] << "\n";
}

static void alertsByRuleAction() {
    int rc[RULE_COUNT];
    alertRuleCounts(rc);
    if (alertCount == 0) { cout << "  No alerts yet. Run detection first.\n"; return; }
    for (int r = 0; r < RULE_COUNT; r++)
        cout << "    " << padRight(rules[r].name, 36) << rc[r] << "\n";
}

static void hourlyActivityAction() {
    if (eventCount == 0) { cout << "  No events yet.\n"; return; }
    int hourly[24];
    hourlyActivity(hourly);
    int maxCount = 0;
    for (int h = 0; h < 24; h++) if (hourly[h] > maxCount) maxCount = hourly[h];
    cout << "  Hourly network activity (all days, hour 0-23):\n";
    for (int h = 0; h < 24; h++) {
        int width = (maxCount > 0) ? (hourly[h] * 40 / maxCount) : 0;
        if (hourly[h] > 0 && width == 0) width = 1;
        cout << "    " << two(h) << ":00 " << padLeft(hourly[h], 4) << " " << string(width, '#') << "\n";
    }
}

static void averageResolutionAction() {
    int avg = averageResolutionMinutes();
    if (avg < 0) cout << "  No Resolved or False Positive alerts yet.\n";
    else cout << "  Average alert resolution time: " << avg
              << " simulated minutes (only closed alerts; each closure advances the simulated clock by 15 minutes).\n";
}

static void dailyReportAction() {
    int day = askInt("  Day number (1-7): ");
    if (day < 1 || day > 7) { cout << "  Invalid day.\n"; return; }
    string fileName;
    if (!writeDailyReport(day, fileName)) { cout << "  Could not write daily report.\n"; return; }
    cout << "  Daily security report for day " << day << " saved to " << fileName << "\n";
}

static void weeklyReportAction() {
    string fileName;
    if (!writeWeeklyReport(fileName)) { cout << "  Could not write weekly report.\n"; return; }
    cout << "  Weekly security report saved to " << fileName << "\n";
}

static void analyticsMenu() {
    bool back = false;
    while (!back) {
        cout << "\n--- Security Analytics Menu (Module 6) ---\n";
        cout << "1. Top 10 alert-generating IPs (max heap)\n";
        cout << "2. Alerts by severity\n";
        cout << "3. Alerts by rule\n";
        cout << "4. Devices by event volume (quick sort)\n";
        cout << "5. Hourly network activity\n";
        cout << "6. Average alert resolution time\n";
        cout << "7. Alerts sorted by severity (insertion sort)\n";
        cout << "8. Daily security report\n";
        cout << "9. Weekly security report\n";
        cout << "0. Back\n";
        int choice;
        if (!readInt("Choice: ", choice)) continue;
        switch (choice) {
            case 1: topIpsAction(); break;
            case 2: alertsBySeverityAction(); break;
            case 3: alertsByRuleAction(); break;
            case 4: compareDeviceVolumesAction(); break;
            case 5: hourlyActivityAction(); break;
            case 6: averageResolutionAction(); break;
            case 7: listAlertsBySeverityAction(); break;
            case 8: dailyReportAction(); break;
            case 9: weeklyReportAction(); break;
            case 0: back = true; break;
            default: cout << "  Invalid option.\n";
        }
    }
}

// ===========================================================
//  SYSTEM MENU, FULL DEMO AND MAIN
// ===========================================================
static bool consoleTraceVerbose = false;

static void saveAction() {
    string message;
    if (saveAll(message)) cout << "  " << message << "\n";
    else cout << "  Save failed: " << message << "\n";
}

static void loadAction() {
    string message;
    if (loadAll(message)) cout << "  " << message << "\n";
    else cout << "  Load failed: " << message << "\n";
}

static void systemMenu() {
    bool back = false;
    while (!back) {
        cout << "\n--- System Menu ---\n";
        cout << "1. Save all data to text files\n";
        cout << "2. Load all data from text files\n";
        cout << "3. Reload default network topology\n";
        cout << "4. Toggle verbose trace output\n";
        cout << "5. Restore default detection rules and indicators (clears alerts)\n";
        cout << "0. Back\n";
        int choice;
        if (!readInt("Choice: ", choice)) continue;
        switch (choice) {
            case 1: saveAction(); break;
            case 2: loadAction(); break;
            case 3:
                initTopology();
                cout << "  Default topology reloaded (" << deviceCount << " devices).\n";
                break;
            case 4:
                consoleTraceVerbose = !consoleTraceVerbose;
                setTraceVerbose(consoleTraceVerbose);
                cout << "  Verbose trace output is now " << (consoleTraceVerbose ? "ON" : "OFF") << ".\n";
                break;
            case 5:
                initDetection();
                cout << "  Default rules, indicators and analyst ring restored; alerts cleared.\n";
                break;
            case 0: back = true; break;
            default: cout << "  Invalid option.\n";
        }
    }
}

static void demoStep(int n, int total, const string &title) {
    cout << "\n==================== DEMO STEP " << n << "/" << total << ": " << title
         << " ====================\n";
}

static void runFullDemo() {
    cout << "\n################################################################\n";
    cout << "#  FULL DEMONSTRATION - simulated data only, no real systems    #\n";
    cout << "################################################################\n";

    demoStep(1, 8, "Fresh network, 1,200 events, queue processing");
    initTopology();
    initDetection();
    int generated = generateEvents(1200);
    int processed = processEventQueue();
    int links = 0;
    for (int i = 0; i < deviceCount; i++)
        for (AdjNode *n = devices[i].head; n; n = n->next)
            if (i < n->to) links++;
    cout << "  Network: " << deviceCount << " devices, " << links << " links\n";
    cout << "  Generated " << generated << " events; FIFO queue processed " << processed
         << " into hash table, AVL tree and tries.\n";
    cout << "  Hash entries: " << hashEntryCount << " | AVL timestamp nodes: " << avlNodeCount()
         << " (height " << avlHeight(avlRoot) << ") | observed IP trie keys: " << trieKeyCount(ipTrie) << "\n";

    demoStep(2, 8, "Shortest path before any failure");
    cout << "  ws-04 to web-server:\n";
    printPathTrace("ws-04", "web-server");

    demoStep(3, 8, "Simulated link cut and alternative path");
    if (setLinkActive("db-server", "web-server", false))
        cout << "  Link db-server <-> web-server is now CUT.\n";
    else cout << "  Link not found.\n";
    cout << "  ws-04 to web-server after the cut (Dijkstra skips the cut link):\n";
    printPathTrace("ws-04", "web-server");
    setLinkActive("db-server", "web-server", true);
    cout << "  Link db-server <-> web-server restored.\n";

    demoStep(4, 8, "Rule-based detection and alert prioritization");
    int created = runDetection();
    cout << "  Rules evaluated on " << eventCount << " events: " << created
         << " alerts created, " << suppressedAlertCount << " duplicates suppressed.\n";
    int sev[5];
    alertSeverityCounts(sev);
    cout << "  Severity totals: Low " << sev[SEV_LOW] << ", Medium " << sev[SEV_MEDIUM]
         << ", High " << sev[SEV_HIGH] << ", Critical " << sev[SEV_CRITICAL] << "\n";
    cout << "  Priority queue holds " << alertHeapSize() << " open alerts. Top: ";
    int top = alertHeapPeek();
    if (top >= 0 && top < alertCount)
        cout << "#" << alerts[top].id << " [" << severityName(alerts[top].severity) << "] "
             << ruleLabel(alerts[top].ruleId) << " from " << alerts[top].srcIp << "\n";
    else cout << "none\n";

    demoStep(5, 8, "Process alerts in priority order and update statuses");
    int processedIdx[3] = {-1, -1, -1};
    for (int k = 0; k < 3; k++) {
        int idx = processNextAlert();
        if (idx < 0) { cout << "  No more Open alerts.\n"; break; }
        processedIdx[k] = idx;
        cout << "  Processed #" << alerts[idx].id << " [" << severityName(alerts[idx].severity)
             << "] " << ruleLabel(alerts[idx].ruleId) << " from " << alerts[idx].srcIp
             << " -> analyst " << analystLabel(alerts[idx].analyst) << " (Investigating)\n";
    }
    if (processedIdx[0] >= 0 && updateAlertStatus(processedIdx[0], ALERT_RESOLVED))
        cout << "  Alert #" << alerts[processedIdx[0]].id << " marked Resolved at simulated minute "
             << alerts[processedIdx[0]].resolvedTime << "\n";
    if (processedIdx[1] >= 0 && updateAlertStatus(processedIdx[1], ALERT_FALSE_POSITIVE))
        cout << "  Alert #" << alerts[processedIdx[1]].id << " marked False Positive at simulated minute "
             << alerts[processedIdx[1]].resolvedTime << "\n";
    cout << "  Investigation history stack depth: " << historyCount << ". Next priority alert: ";
    int nxt = alertHeapPeek();
    if (nxt >= 0 && nxt < alertCount)
        cout << "#" << alerts[nxt].id << " [" << severityName(alerts[nxt].severity) << "]\n";
    else cout << "none\n";

    demoStep(6, 8, "Investigate source IP 203.0.113.66");
    int idxArr[MAX_EVENTS];
    int cnt = collectEventsForIp("203.0.113.66", idxArr);
    cout << "  Hash lookup found " << cnt << " events for 203.0.113.66; suspicious trie match: "
         << (isSuspiciousSource("203.0.113.66") ? "yes" : "no") << "\n";
    for (int i = 0; i < cnt && i < 3; i++) printEventLine(events[idxArr[i]]);
    if (cnt > 3) cout << "  ... (" << (cnt - 3) << " more events in the event array)\n";
    int ipAlerts = 0;
    for (int i = 0; i < alertCount; i++) if (alerts[i].srcIp == "203.0.113.66") ipAlerts++;
    cout << "  Alerts linked to this IP: " << ipAlerts << "\n";
    string prefMatches[16];
    int pm = triePrefixSearch(ipTrie, "198.51.100.", prefMatches, 16);
    cout << "  Trie prefix search '198.51.100.' -> " << pm << " observed IP(s):";
    for (int i = 0; i < pm; i++) cout << " " << prefMatches[i];
    cout << "\n";

    demoStep(7, 8, "Chronological suspicious timeline (AVL in-order)");
    int tl[MAX_EVENTS];
    int tn = collectSuspiciousTimeline(tl);
    cout << "  " << tn << " suspicious or restricted events in time order; first 5:\n";
    for (int i = 0; i < tn && i < 5; i++) {
        const Event &e = events[tl[i]];
        cout << "    " << formatTime(e.time) << " id " << e.id << " " << eventTypeName(e.type)
             << " " << e.srcIp << " -> " << e.dstIp;
        if (!e.service.empty()) cout << " (" << e.service << ")";
        cout << "\n";
    }

    demoStep(8, 8, "Analytics, reports and save");
    RankItem topIps[10];
    int tip = topAlertIps(topIps, 10);
    cout << "  Top alert-generating IPs (max heap):\n";
    for (int i = 0; i < tip && i < 5; i++)
        cout << "    " << (i + 1) << ". " << topIps[i].name << " - " << topIps[i].score << " alerts\n";
    RankItem devs[MAX_DEVICES];
    int dn = rankDeviceVolumes(devs);
    cout << "  Busiest devices by event volume (quick sort): ";
    for (int i = 0; i < dn && i < 4; i++) {
        if (i > 0) cout << ", ";
        cout << devs[i].name << " (" << devs[i].score << ")";
    }
    cout << "\n";
    int avg = averageResolutionMinutes();
    cout << "  Average alert resolution time: ";
    if (avg < 0) cout << "no closed alerts\n";
    else cout << avg << " simulated minutes\n";
    int hourly[24];
    hourlyActivity(hourly);
    cout << "  Hourly activity 0-23:";
    for (int h = 0; h < 24; h++) cout << " " << hourly[h];
    cout << "\n";
    string fileName;
    if (writeIncidentReport("203.0.113.66", fileName))
        cout << "  Incident report saved: " << fileName << "\n";
    if (writeWeeklyReport(fileName))
        cout << "  Weekly report saved: " << fileName << "\n";
    string message;
    if (saveAll(message)) cout << "  State saved: " << message << "\n";
    else cout << "  Save failed: " << message << "\n";
    cout << "\n#################### FULL DEMONSTRATION COMPLETE ####################\n";
}

// ---------------- main menu ----------------
int main() {
    cout << "==========================================================\n";
    cout << "  SENTINEL GRID - Cybersecurity Network Monitoring & IDS\n";
    cout << "  Simulated data only. No real systems are contacted.\n";
    cout << "==========================================================\n";

    initDetection();
    initTopology();
    cout << "  Default topology loaded: " << deviceCount << " devices.\n";
    cout << "  Detection rules and suspicious indicators loaded.\n";

    bool running = true;
    while (running) {
        cout << "\n--- Main Menu ---\n";
        cout << "1. Network topology (Module 1)\n";
        cout << "2. Events and indexes (Module 2)\n";
        cout << "3. Suspicious activity detection (Module 3)\n";
        cout << "4. Alert management (Module 4)\n";
        cout << "5. Network investigation (Module 5)\n";
        cout << "6. Security analytics (Module 6)\n";
        cout << "7. System: save / load / settings\n";
        cout << "8. Run full demonstration\n";
        cout << "0. Exit\n";
        int choice;
        if (!readInt("Choice: ", choice)) {
            if (cin.eof()) break;
            continue;
        }
        switch (choice) {
            case 1: topologyMenu(); break;
            case 2: eventMenu(); break;
            case 3: detectionMenu(); break;
            case 4: alertsMenu(); break;
            case 5: investigationMenu(); break;
            case 6: analyticsMenu(); break;
            case 7: systemMenu(); break;
            case 8: runFullDemo(); break;
            case 0: running = false; break;
            default: cout << "  Invalid option.\n";
        }
    }
    clearGraph();
    trieClear(ipTrie);
    trieClear(suspiciousTrie);
    hashClear();
    avlClear();
    queueClear();
    historyClear();
    alertHeapClear();
    dllClear();
    cout << "Goodbye.\n";
    return 0;
}
