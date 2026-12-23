#include "monitor.h"
#include "trace.h"

// ===========================================================
//  MODULE 1 - NETWORK TOPOLOGY GRAPH (adjacency list)
//  Undirected weighted graph. Offline devices and inactive
//  links are ignored by every traversal and shortest path.
// ===========================================================

Device devices[MAX_DEVICES];
int deviceCount = 0;

const char *deviceTypeName(int type) {
    switch (type) {
        case DEV_ROUTER: return "Router";
        case DEV_SWITCH: return "Switch";
        case DEV_WORKSTATION: return "Workstation";
        case DEV_SERVER: return "Server";
    }
    return "Unknown";
}

void clearGraph() {
    for (int i = 0; i < deviceCount; i++) {
        AdjNode *p = devices[i].head;
        while (p) {
            AdjNode *next = p->next;
            delete p;
            p = next;
        }
    }
    for (int i = 0; i < deviceCount; i++) devices[i] = Device();
    deviceCount = 0;
}

int findDevice(const string &id) {
    for (int i = 0; i < deviceCount; i++)
        if (devices[i].id == id) return i;
    return -1;
}

int findDeviceByIp(const string &ip) {
    for (int i = 0; i < deviceCount; i++)
        if (devices[i].ip == ip) return i;
    return -1;
}

static bool hasBlankChar(const string &s) {
    for (int i = 0; i < (int)s.size(); i++)
        if (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n') return true;
    return false;
}

int addDevice(const string &id, const string &ip, int type) {
    if (id.empty() || ip.empty() || hasBlankChar(id) || hasBlankChar(ip)) return -1;
    if (type < DEV_ROUTER || type > DEV_SERVER) return -1;
    if (findDevice(id) != -1) return -1;            // duplicate ID
    if (findDeviceByIp(ip) != -1) return -1;        // duplicate IP
    if (deviceCount >= MAX_DEVICES) return -1;      // full
    int idx = deviceCount++;
    devices[idx] = Device();
    devices[idx].id = id;
    devices[idx].ip = ip;
    devices[idx].type = type;
    devices[idx].online = true;
    trace("graph", "addDevice", "append", id, idx, type);
    return idx;
}

static int removeAdjNodes(int from, int to) {
    int removed = 0;
    AdjNode *p = devices[from].head, *prev = NULL;
    while (p) {
        AdjNode *next = p->next;
        if (p->to == to) {
            if (prev) prev->next = next;
            else devices[from].head = next;
            delete p;
            removed++;
        } else {
            prev = p;
        }
        p = next;
    }
    return removed;
}

bool removeDevice(const string &id) {
    int idx = findDevice(id);
    if (idx == -1) return false;
    traceBegin("graph", "removeDevice");
    trace("graph", "removeDevice", "visit", id, idx, 0);

    AdjNode *p = devices[idx].head;
    while (p) {
        AdjNode *next = p->next;
        delete p;
        p = next;
    }
    devices[idx].head = NULL;

    for (int i = 0; i < deviceCount; i++) {
        if (i == idx) continue;
        removeAdjNodes(i, idx);
        for (AdjNode *n = devices[i].head; n; n = n->next)
            if (n->to > idx) n->to--;
    }
    for (int i = idx; i < deviceCount - 1; i++) devices[i] = devices[i + 1];
    devices[deviceCount - 1] = Device();
    deviceCount--;
    traceEnd();
    return true;
}

bool addLinkByIndex(int a, int b, int latency) {
    if (a < 0 || a >= deviceCount || b < 0 || b >= deviceCount) return false;
    if (a == b || latency <= 0) return false;
    for (AdjNode *n = devices[a].head; n; n = n->next)
        if (n->to == b) return false;               // duplicate link

    traceBegin("graph", "addLink");
    AdjNode *ab = new AdjNode();
    ab->to = b;
    ab->latency = latency;
    ab->next = devices[a].head;
    devices[a].head = ab;
    AdjNode *ba = new AdjNode();
    ba->to = a;
    ba->latency = latency;
    ba->next = devices[b].head;
    devices[b].head = ba;
    trace("graph", "addLink", "append", devices[a].id + " -> " + devices[b].id, b, latency);
    trace("graph", "addLink", "append", devices[b].id + " -> " + devices[a].id, a, latency);
    traceEnd();
    return true;
}

bool addLink(const string &a, const string &b, int latency) {
    int u = findDevice(a), v = findDevice(b);
    if (u == -1 || v == -1) return false;
    return addLinkByIndex(u, v, latency);
}

bool removeLink(const string &a, const string &b) {
    int u = findDevice(a), v = findDevice(b);
    if (u == -1 || v == -1 || u == v) return false;
    traceBegin("graph", "removeLink");
    int n = removeAdjNodes(u, v) + removeAdjNodes(v, u);
    trace("graph", "removeLink", "delete", a + " - " + b, u, n);
    traceEnd();
    return n > 0;
}

bool setLinkActive(const string &a, const string &b, bool up) {
    int u = findDevice(a), v = findDevice(b);
    if (u == -1 || v == -1 || u == v) return false;
    bool foundUV = false, foundVU = false;
    for (AdjNode *n = devices[u].head; n; n = n->next)
        if (n->to == v) { n->active = up; foundUV = true; }
    for (AdjNode *n = devices[v].head; n; n = n->next)
        if (n->to == u) { n->active = up; foundVU = true; }
    if (foundUV && foundVU)
        trace("graph", "setLink", up ? "restore" : "cut", a + " - " + b, u, up ? 1 : 0);
    return foundUV && foundVU;
}

void setDeviceOnline(int index, bool online) {
    if (index < 0 || index >= deviceCount) return;
    devices[index].online = online;
    trace("graph", "setDevice", online ? "restore" : "fail", devices[index].id, index, online ? 1 : 0);
}

int onlineDeviceCount() {
    int n = 0;
    for (int i = 0; i < deviceCount; i++) if (devices[i].online) n++;
    return n;
}

// ---------------- BFS ----------------
// Hops from src through active links and online devices.
int graphBfs(int src, int hops[], int parent[], int order[]) {
    for (int i = 0; i < deviceCount; i++) { hops[i] = -1; parent[i] = -1; }
    if (src < 0 || src >= deviceCount || !devices[src].online) return 0;

    traceBegin("graph", "bfs");
    int q[MAX_DEVICES];
    int front = 0, back = 0, count = 0;
    hops[src] = 0;
    q[back++] = src;
    trace("graph", "bfs", "discover", devices[src].id, src, 0);

    while (front < back) {
        int u = q[front++];
        order[count++] = u;
        trace("graph", "bfs", "visit", devices[u].id, u, hops[u]);
        for (AdjNode *e = devices[u].head; e; e = e->next) {
            int v = e->to;
            if (!e->active || !devices[v].online) continue;   // failed link/device
            if (hops[v] == -1) {
                hops[v] = hops[u] + 1;
                parent[v] = u;
                q[back++] = v;
                trace("graph", "bfs", "discover", devices[v].id, v, hops[v]);
            }
        }
    }
    traceEnd();
    return count;
}

// ---------------- DFS ----------------
static void dfsVisit(int u, int depth, int parent[], int order[], int &count) {
    order[count++] = u;
    trace("graph", "dfs", "visit", devices[u].id, u, depth);
    for (AdjNode *e = devices[u].head; e; e = e->next) {
        int v = e->to;
        if (!e->active || !devices[v].online) continue;
        if (parent[v] == -2) {                 // unvisited marker
            parent[v] = u;
            trace("graph", "dfs", "discover", devices[v].id, v, depth + 1);
            dfsVisit(v, depth + 1, parent, order, count);
        }
    }
}

int graphDfs(int src, int order[], int parent[]) {
    for (int i = 0; i < deviceCount; i++) parent[i] = -2;
    if (src < 0 || src >= deviceCount || !devices[src].online) return 0;
    traceBegin("graph", "dfs");
    parent[src] = -1;
    int count = 0;
    trace("graph", "dfs", "discover", devices[src].id, src, 0);
    dfsVisit(src, 0, parent, order, count);
    traceEnd();
    return count;
}

// ---------------- Dijkstra ----------------
// Shortest latency path. O(V^2 + E) with an array scan (no STL heap).
int graphDijkstra(int src, int dist[], int parent[], int order[]) {
    bool done[MAX_DEVICES];
    for (int i = 0; i < deviceCount; i++) {
        dist[i] = -1; parent[i] = -1; done[i] = false;
    }
    if (src < 0 || src >= deviceCount || !devices[src].online) return 0;

    traceBegin("graph", "dijkstra");
    dist[src] = 0;
    trace("graph", "dijkstra", "discover", devices[src].id, src, 0);
    int count = 0;

    for (int step = 0; step < deviceCount; step++) {
        int u = -1;
        for (int i = 0; i < deviceCount; i++)
            if (!done[i] && devices[i].online && dist[i] != -1 &&
                (u == -1 || dist[i] < dist[u]))
                u = i;
        if (u == -1) break;                    // remaining devices unreachable
        done[u] = true;
        order[count++] = u;
        trace("graph", "dijkstra", "select", devices[u].id, u, dist[u]);

        for (AdjNode *e = devices[u].head; e; e = e->next) {
            int v = e->to;
            if (!e->active || !devices[v].online || done[v]) continue;
            int nd = dist[u] + e->latency;
            if (dist[v] == -1 || nd < dist[v]) {
                dist[v] = nd;
                parent[v] = u;
                trace("graph", "dijkstra", "relax",
                      devices[u].id + " -> " + devices[v].id, v, nd);
            } else {
                trace("graph", "dijkstra", "compare",
                      devices[u].id + " -> " + devices[v].id, v, dist[v]);
            }
        }
    }
    traceEnd();
    return count;
}

// ---------------- Prim ----------------
// Minimum-latency spanning tree over the online devices.
// Returns the number of tree edges; fewer than online-1 means disconnected.
int graphPrim(int start, int mstU[], int mstV[], int mstW[]) {
    if (start < 0 || start >= deviceCount || !devices[start].online) return 0;
    bool used[MAX_DEVICES];
    int minCost[MAX_DEVICES], parent[MAX_DEVICES];
    for (int i = 0; i < deviceCount; i++) {
        used[i] = false; minCost[i] = -1; parent[i] = -1;
    }
    minCost[start] = 0;
    int edgeCount = 0;

    traceBegin("graph", "prim");
    for (int step = 0; step < deviceCount; step++) {
        int u = -1;
        for (int i = 0; i < deviceCount; i++)
            if (!used[i] && devices[i].online && minCost[i] != -1 &&
                (u == -1 || minCost[i] < minCost[u]))
                u = i;
        if (u == -1) break;
        used[u] = true;
        if (parent[u] != -1) {
            mstU[edgeCount] = parent[u];
            mstV[edgeCount] = u;
            mstW[edgeCount] = minCost[u];
            edgeCount++;
            trace("graph", "prim", "select",
                  devices[parent[u]].id + " - " + devices[u].id, u, minCost[u]);
        } else {
            trace("graph", "prim", "discover", devices[u].id, u, 0);
        }
        for (AdjNode *e = devices[u].head; e; e = e->next) {
            int v = e->to;
            if (!e->active || !devices[v].online || used[v]) continue;
            if (minCost[v] == -1 || e->latency < minCost[v]) {
                minCost[v] = e->latency;
                parent[v] = u;
                trace("graph", "prim", "relax",
                      devices[u].id + " -> " + devices[v].id, v, e->latency);
            }
        }
    }
    traceEnd();
    return edgeCount;
}

// ---------------- path string ----------------
static bool appendPath(int v, int src, const int parent[], string &out) {
    if (v == src) {
        out += devices[v].id;
        return true;
    }
    if (v < 0 || v >= deviceCount || parent[v] < 0) return false;
    if (!appendPath(parent[v], src, parent, out)) return false;
    out += " -> " + devices[v].id;
    return true;
}

string buildPath(int src, int dst, const int parent[]) {
    if (src < 0 || src >= deviceCount || dst < 0 || dst >= deviceCount) return "";
    string out;
    if (!appendPath(dst, src, parent, out)) return "";
    return out;
}

// ===========================================================
//  MODULE 2 - HASH TABLE (separate chaining), TIME AVL,
//  LINKED QUEUE, MERGE SORT, LINEAR / BINARY SEARCH
// ===========================================================

// ---------------- hash table ----------------
HashEntry *hashTable[HASH_SIZE] = {NULL};
int hashEntryCount = 0;

int hashIpIndex(const string &ip) {
    unsigned int h = 5381;
    for (int i = 0; i < (int)ip.size(); i++)
        h = h * 33u + (unsigned char)ip[i];
    return (int)(h % HASH_SIZE);
}

void hashClear() {
    for (int b = 0; b < HASH_SIZE; b++) {
        HashEntry *e = hashTable[b];
        while (e) {
            HashEntry *nextE = e->next;
            EventPtr *p = e->events;
            while (p) {
                EventPtr *nextP = p->next;
                delete p;
                p = nextP;
            }
            delete e;
            e = nextE;
        }
        hashTable[b] = NULL;
    }
    hashEntryCount = 0;
}

static HashEntry *findEntryNoTrace(const string &ip, int &bucket, int &probes) {
    bucket = hashIpIndex(ip);
    probes = 0;
    for (HashEntry *e = hashTable[bucket]; e; e = e->next, probes++)
        if (e->key == ip) return e;
    return NULL;
}

void hashInsertEvent(const string &ip, int eventIndex) {
    traceBegin("hash", "insert");
    int b = hashIpIndex(ip);
    trace("hash", "insert", "bucket", ip, b, eventIndex);

    HashEntry *e = hashTable[b];
    int probes = 0;
    while (e && e->key != ip) {
        trace("hash", "insert", "collision", e->key, b, probes);
        e = e->next;
        probes++;
    }

    if (!e) {
        e = new HashEntry();
        e->key = ip;
        e->next = hashTable[b];
        hashTable[b] = e;
        hashEntryCount++;
        trace("hash", "insert", "newEntry", ip, b, probes);
    } else {
        trace("hash", "insert", "foundEntry", ip, b, probes);
    }

    for (EventPtr *p = e->events; p; p = p->next) {
        if (p->eventIndex == eventIndex) {
            trace("hash", "insert", "duplicate", ip, b, eventIndex);
            traceEnd();
            return;
        }
    }
    EventPtr *node = new EventPtr(eventIndex);   // head insert, O(1)
    node->next = e->events;
    e->events = node;
    trace("hash", "insert", "store", ip, b, eventIndex);
    traceEnd();
}

HashEntry *hashFind(const string &ip) {
    traceBegin("hash", "lookup");
    int b = hashIpIndex(ip);
    trace("hash", "lookup", "bucket", ip, b, 0);
    HashEntry *e = hashTable[b];
    int probes = 0;
    while (e) {
        if (e->key == ip) {
            trace("hash", "lookup", "found", ip, b, probes);
            traceEnd();
            return e;
        }
        trace("hash", "lookup", "collision", e->key, b, probes);
        e = e->next;
        probes++;
    }
    trace("hash", "lookup", "notFound", ip, b, probes);
    traceEnd();
    return NULL;
}

int hashEventCount(const string &ip) {
    HashEntry *e = hashFind(ip);
    int n = 0;
    if (e) for (EventPtr *p = e->events; p; p = p->next) n++;
    return n;
}

int hashRemoveIp(const string &ip) {
    int b = hashIpIndex(ip);
    HashEntry *e = hashTable[b], *prev = NULL;
    while (e && e->key != ip) { prev = e; e = e->next; }
    if (!e) return 0;

    traceBegin("hash", "remove");
    int removed = 0;
    EventPtr *p = e->events;
    while (p) {
        EventPtr *nextP = p->next;
        delete p;
        p = nextP;
        removed++;
    }
    if (prev) prev->next = e->next;
    else hashTable[b] = e->next;
    trace("hash", "remove", "unlink", ip, b, removed);
    delete e;
    hashEntryCount--;
    traceEnd();
    return removed;                 // number of event links removed
}

void hashAddAlert(const string &ip) {
    int b = hashIpIndex(ip), probes = 0;
    HashEntry *e = findEntryNoTrace(ip, b, probes);
    if (!e) {
        e = new HashEntry();
        e->key = ip;
        e->next = hashTable[b];
        hashTable[b] = e;
        hashEntryCount++;
    }
    e->alertCount++;
}

void hashClearAlertCounts() {
    for (int b = 0; b < HASH_SIZE; b++)
        for (HashEntry *e = hashTable[b]; e; e = e->next) e->alertCount = 0;
}

int hashMaxChainLength() {
    int best = 0;
    for (int b = 0; b < HASH_SIZE; b++) {
        int len = 0;
        for (HashEntry *e = hashTable[b]; e; e = e->next) len++;
        if (len > best) best = len;
    }
    return best;
}

int hashUsedBuckets() {
    int used = 0;
    for (int b = 0; b < HASH_SIZE; b++)
        if (hashTable[b]) used++;
    return used;
}

// ---------------- time-indexed AVL tree ----------------
TimeNode *avlRoot = NULL;
int avlNodes = 0;

int avlHeight(TimeNode *n) { return n ? n->height : -1; }

int avlBalance(TimeNode *n) {
    return n ? avlHeight(n->left) - avlHeight(n->right) : 0;
}

static void updateHeight(TimeNode *n) {
    int l = avlHeight(n->left), r = avlHeight(n->right);
    n->height = 1 + (l > r ? l : r);
}

static string avlOp = "insert";

static TimeNode *rotateRightTree(TimeNode *root) {
    TimeNode *newRoot = root->left;
    root->left = newRoot->right;
    newRoot->right = root;
    updateHeight(root);                 // lower node first
    updateHeight(newRoot);
    trace("avl", avlOp, "rotateRight", to_string(newRoot->time),
          newRoot->time, avlBalance(newRoot));
    return newRoot;
}

static TimeNode *rotateLeftTree(TimeNode *root) {
    TimeNode *newRoot = root->right;
    root->right = newRoot->left;
    newRoot->left = root;
    updateHeight(root);
    updateHeight(newRoot);
    trace("avl", avlOp, "rotateLeft", to_string(newRoot->time),
          newRoot->time, avlBalance(newRoot));
    return newRoot;
}

static TimeNode *rebalanceTree(TimeNode *root) {
    updateHeight(root);
    int bf = avlBalance(root);
    if (bf > 1) {
        if (avlBalance(root->left) < 0)              // Left-Right
            root->left = rotateLeftTree(root->left);
        return rotateRightTree(root);                // Left-Left
    }
    if (bf < -1) {
        if (avlBalance(root->right) > 0)             // Right-Left
            root->right = rotateRightTree(root->right);
        return rotateLeftTree(root);                 // Right-Right
    }
    return root;
}

static TimeNode *insertTimeNode(TimeNode *root, int time, int eventIndex) {
    if (!root) {
        root = new TimeNode(time);
        root->events = new EventPtr(eventIndex);
        avlNodes++;
        trace("avl", avlOp, "newNode", to_string(time), time, eventIndex);
        return root;
    }
    if (time < root->time) {
        trace("avl", avlOp, "goLeft", to_string(time), root->time, eventIndex);
        root->left = insertTimeNode(root->left, time, eventIndex);
    } else if (time > root->time) {
        trace("avl", avlOp, "goRight", to_string(time), root->time, eventIndex);
        root->right = insertTimeNode(root->right, time, eventIndex);
    } else {
        // same timestamp: keep the node, store the event in its list
        EventPtr *node = new EventPtr(eventIndex);
        node->next = root->events;
        root->events = node;
        trace("avl", avlOp, "sameTime", to_string(time), time, eventIndex);
        return root;                                  // tree shape unchanged
    }
    return rebalanceTree(root);
}

void avlInsert(int time, int eventIndex) {
    avlOp = "insert";
    traceBegin("avl", "insert");
    avlRoot = insertTimeNode(avlRoot, time, eventIndex);
    traceEnd();
}

static TimeNode *minTimeNode(TimeNode *n) {
    while (n && n->left) n = n->left;
    return n;
}

static EventPtr *removeEventFromList(EventPtr *list, int eventIndex, bool &removed) {
    if (!list) return NULL;
    if (list->eventIndex == eventIndex) {
        removed = true;
        EventPtr *next = list->next;
        delete list;
        return next;
    }
    list->next = removeEventFromList(list->next, eventIndex, removed);
    return list;
}

static TimeNode *removeMinNode(TimeNode *root) {
    if (!root->left) {
        TimeNode *right = root->right;
        root->right = NULL;
        delete root;                                  // its event list was moved out
        return right;
    }
    root->left = removeMinNode(root->left);
    return rebalanceTree(root);
}

static TimeNode *removeTimeNode(TimeNode *root, int time, int eventIndex, bool &removed) {
    if (!root) return NULL;
    if (time < root->time) {
        trace("avl", avlOp, "goLeft", to_string(time), root->time, eventIndex);
        root->left = removeTimeNode(root->left, time, eventIndex, removed);
    } else if (time > root->time) {
        trace("avl", avlOp, "goRight", to_string(time), root->time, eventIndex);
        root->right = removeTimeNode(root->right, time, eventIndex, removed);
    } else {
        bool got = false;
        root->events = removeEventFromList(root->events, eventIndex, got);
        if (!got) {
            trace("avl", avlOp, "notFound", to_string(time), time, eventIndex);
            return root;
        }
        removed = true;
        if (root->events) {
            trace("avl", avlOp, "sameTime", to_string(time), root->time, eventIndex);
            return root;                              // node still holds other events
        }
        if (!root->left || !root->right) {            // zero or one child
            TimeNode *child = root->left ? root->left : root->right;
            trace("avl", avlOp, "deleteNode", to_string(time), time, 0);
            delete root;
            avlNodes--;
            return child;
        }
        TimeNode *succ = minTimeNode(root->right);    // two children: successor
        root->time = succ->time;
        root->events = succ->events;
        root->right = removeMinNode(root->right);
        avlNodes--;
        trace("avl", avlOp, "replaceNode", to_string(time), root->time, eventIndex);
    }
    return rebalanceTree(root);
}

bool avlRemove(int time, int eventIndex) {
    avlOp = "remove";
    traceBegin("avl", "remove");
    bool removed = false;
    avlRoot = removeTimeNode(avlRoot, time, eventIndex, removed);
    trace("avl", avlOp, removed ? "removed" : "missing", to_string(time), time, eventIndex);
    traceEnd();
    return removed;
}

TimeNode *avlFindTime(int time) {
    TimeNode *p = avlRoot;
    while (p) {
        if (time < p->time) p = p->left;
        else if (time > p->time) p = p->right;
        else return p;
    }
    return NULL;
}

static void clearTimeSubtree(TimeNode *n) {
    if (!n) return;
    clearTimeSubtree(n->left);
    clearTimeSubtree(n->right);
    EventPtr *p = n->events;
    while (p) {
        EventPtr *next = p->next;
        delete p;
        p = next;
    }
    delete n;
}

void avlClear() {
    clearTimeSubtree(avlRoot);
    avlRoot = NULL;
    avlNodes = 0;
}

static int countTimeNodes(TimeNode *n) {
    if (!n) return 0;
    return 1 + countTimeNodes(n->left) + countTimeNodes(n->right);
}

int avlNodeCount() { return countTimeNodes(avlRoot); }

static void rangeCollect(TimeNode *n, int lo, int hi, int out[], int &count) {
    if (!n || count >= MAX_EVENTS) return;
    if (n->time > lo) rangeCollect(n->left, lo, hi, out, count);
    if (n->time >= lo && n->time <= hi) {
        for (EventPtr *p = n->events; p && count < MAX_EVENTS; p = p->next) {
            out[count++] = p->eventIndex;
            trace("avl", "range", "collect", to_string(n->time), n->time, p->eventIndex);
        }
    }
    if (n->time < hi) rangeCollect(n->right, lo, hi, out, count);
}

int avlRange(int t1, int t2, int out[]) {
    int count = 0;
    if (t1 > t2) { int tmp = t1; t1 = t2; t2 = tmp; }
    traceBegin("avl", "range");
    rangeCollect(avlRoot, t1, t2, out, count);
    traceEnd();
    return count;
}

// ---------------- linked event queue ----------------
QueueNode *queueFront = NULL;
QueueNode *queueRear = NULL;
int queueCount = 0;

void queueClear() {
    QueueNode *p = queueFront;
    while (p) {
        QueueNode *next = p->next;
        delete p;
        p = next;
    }
    queueFront = queueRear = NULL;
    queueCount = 0;
}

void enqueueEvent(int eventIndex) {
    QueueNode *node = new QueueNode(eventIndex);
    if (!queueRear) queueFront = queueRear = node;
    else { queueRear->next = node; queueRear = node; }
    queueCount++;
    trace("queue", "incoming", "enqueue", events[eventIndex].srcIp, queueCount, eventIndex);
}

int dequeueEvent() {
    if (!queueFront) {
        trace("queue", "incoming", "empty", "", 0, -1);
        return -1;
    }
    QueueNode *node = queueFront;
    int idx = node->eventIndex;
    queueFront = node->next;
    if (!queueFront) queueRear = NULL;
    delete node;
    queueCount--;
    trace("queue", "incoming", "dequeue", events[idx].srcIp, queueCount, idx);
    return idx;
}

int queueSize() { return queueCount; }

// ---------------- merge sort: events by time, then id ----------------
static Event mergeBuffer[MAX_EVENTS];

static void mergeRange(int left, int mid, int right) {
    int i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        bool takeLeft = events[i].time < events[j].time ||
                        (events[i].time == events[j].time && events[i].id <= events[j].id);
        trace("sort", "merge", "compare", "", i, j);
        if (takeLeft) mergeBuffer[k++] = events[i++];
        else mergeBuffer[k++] = events[j++];
    }
    while (i <= mid) mergeBuffer[k++] = events[i++];
    while (j <= right) mergeBuffer[k++] = events[j++];
    for (int x = left; x <= right; x++) {
        events[x] = mergeBuffer[x];
        trace("sort", "merge", "write", "", x, events[x].time);
    }
}

static void mergeSortRec(int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortRec(left, mid);
    mergeSortRec(mid + 1, right);
    mergeRange(left, mid, right);
}

void mergeSortEvents() {
    traceBegin("sort", "merge");
    if (eventCount > 1) mergeSortRec(0, eventCount - 1);
    traceEnd();
}

// ---------------- binary search over events[] by time ----------------
int lowerBoundTime(int minute) {
    traceBegin("search", "binary");
    int lo = 0, hi = eventCount;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        trace("search", "binary", "compare", "", mid, events[mid].time);
        if (events[mid].time < minute) lo = mid + 1;
        else hi = mid;
    }
    trace("search", "binary", "found", "", lo, minute);
    traceEnd();
    return lo;                      // first index with time >= minute
}

int upperBoundTime(int minute) {
    int lo = 0, hi = eventCount;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (events[mid].time <= minute) lo = mid + 1;
        else hi = mid;
    }
    return lo;                      // first index with time > minute
}

// ---------------- linear search by event id ----------------
int linearSearchEventById(int id) {
    traceBegin("search", "linear");
    for (int i = 0; i < eventCount; i++) {
        trace("search", "linear", "compare", "", i, events[i].id);
        if (events[i].id == id) {
            trace("search", "linear", "found", "", i, id);
            traceEnd();
            return i;
        }
    }
    trace("search", "linear", "notFound", "", -1, id);
    traceEnd();
    return -1;
}

// ===========================================================
//  MODULE 3 - TRIE (IP-prefix matching)
// ===========================================================
TrieNode *ipTrie = NULL;
TrieNode *suspiciousTrie = NULL;

static int trieCharIndex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c == '.') return 10;
    if (c == ':') return 11;
    return -1;
}

static char trieCharFromIndex(int i) {
    if (i >= 0 && i <= 9) return (char)('0' + i);
    if (i == 10) return '.';
    return ':';
}

static bool trieHasChildren(TrieNode *n) {
    for (int i = 0; i < TRIE_ALPHA; i++) if (n->child[i]) return true;
    return false;
}

static void clearTrieNodes(TrieNode *n) {
    if (!n) return;
    for (int i = 0; i < TRIE_ALPHA; i++) clearTrieNodes(n->child[i]);
    delete n;
}

void trieClear(TrieNode *&root) {
    clearTrieNodes(root);
    root = NULL;
}

bool trieInsert(TrieNode *&root, const string &key) {
    if (key.empty()) return false;
    traceBegin("trie", "insert");
    if (!root) root = new TrieNode();
    TrieNode *p = root;
    for (int i = 0; i < (int)key.size(); i++) {
        int idx = trieCharIndex(key[i]);
        if (idx < 0) {
            trace("trie", "insert", "invalidChar", key, i, 0);
            traceEnd();
            return false;
        }
        if (!p->child[idx]) {
            p->child[idx] = new TrieNode();
            trace("trie", "insert", "newNode", key, i, idx);
        } else {
            trace("trie", "insert", "step", key, i, idx);
        }
        p = p->child[idx];
    }
    bool added = !p->isEnd;
    p->isEnd = true;
    trace("trie", "insert", added ? "newKey" : "exists", key, (int)key.size(), 0);
    traceEnd();
    return added;
}

// True when any stored key is a prefix of key (e.g. "198.51.100." matches an IP).
bool trieContainsPrefix(TrieNode *root, const string &key) {
    if (!root || key.empty()) return false;
    TrieNode *p = root;
    for (int i = 0; i < (int)key.size(); i++) {
        int idx = trieCharIndex(key[i]);
        if (idx < 0 || !p->child[idx]) return false;
        p = p->child[idx];
        if (p->isEnd) return true;
    }
    return false;
}

static void collectTrieKeys(TrieNode *n, string &current, string out[], int maxOut, int &count) {
    if (!n || count >= maxOut) return;
    if (n->isEnd) {
        out[count++] = current;
        trace("trie", "prefix", "match", current, count, 0);
    }
    for (int i = 0; i < TRIE_ALPHA && count < maxOut; i++) {
        if (!n->child[i]) continue;
        current += trieCharFromIndex(i);
        collectTrieKeys(n->child[i], current, out, maxOut, count);
        current.erase(current.size() - 1);
    }
}

int triePrefixSearch(TrieNode *root, const string &prefix, string out[], int maxOut) {
    traceBegin("trie", "prefix");
    if (!root || maxOut <= 0) { traceEnd(); return 0; }
    TrieNode *p = root;
    for (int i = 0; i < (int)prefix.size(); i++) {
        int idx = trieCharIndex(prefix[i]);
        if (idx < 0 || !p->child[idx]) {
            trace("trie", "prefix", "noMatch", prefix, i, 0);
            traceEnd();
            return 0;
        }
        p = p->child[idx];
        trace("trie", "prefix", "step", prefix, i, idx);
    }
    string current = prefix;
    int count = 0;
    collectTrieKeys(p, current, out, maxOut, count);
    traceEnd();
    return count;
}

static TrieNode *removeTrieNode(TrieNode *node, const string &key, int pos, bool &removed) {
    if (!node) return NULL;
    if (pos == (int)key.size()) {
        if (node->isEnd) {
            node->isEnd = false;
            removed = true;
            trace("trie", "remove", "clearKey", key, pos, 0);
        }
    } else {
        int idx = trieCharIndex(key[pos]);
        if (idx >= 0 && node->child[idx])
            node->child[idx] = removeTrieNode(node->child[idx], key, pos + 1, removed);
    }
    if (!node->isEnd && !trieHasChildren(node)) {
        trace("trie", "remove", "prune", key, pos, 0);
        delete node;
        return NULL;
    }
    return node;
}

bool trieRemove(TrieNode *&root, const string &key) {
    traceBegin("trie", "remove");
    bool removed = false;
    root = removeTrieNode(root, key, 0, removed);
    trace("trie", "remove", removed ? "removed" : "missing", key, 0, 0);
    traceEnd();
    return removed;
}

static int countTrieNodes(TrieNode *n) {
    if (!n) return 0;
    int total = 1;
    for (int i = 0; i < TRIE_ALPHA; i++) total += countTrieNodes(n->child[i]);
    return total;
}

static int countTrieKeys(TrieNode *n) {
    if (!n) return 0;
    int total = n->isEnd ? 1 : 0;
    for (int i = 0; i < TRIE_ALPHA; i++) total += countTrieKeys(n->child[i]);
    return total;
}

int trieNodeCount(TrieNode *root) { return countTrieNodes(root); }
int trieKeyCount(TrieNode *root) { return countTrieKeys(root); }

// ===========================================================
//  MODULE 4 - ALERT PRIORITY QUEUE, RANK MAX-HEAP,
//  ANALYST CIRCULAR QUEUE, HISTORY STACK, SORTS
// ===========================================================

// ---------------- alert min-heap (priority queue) ----------------
static int alertHeap[MAX_ALERTS];
static int alertHeapCount = 0;

// "a comes before b" in the queue: higher severity, earlier event, lower id.
static bool alertComesFirst(int a, int b) {
    const Alert &A = alerts[a], &B = alerts[b];
    if (A.severity != B.severity) return A.severity > B.severity;
    if (A.time != B.time) return A.time < B.time;
    return A.id < B.id;
}

void alertHeapClear() {
    alertHeapCount = 0;
    trace("heap", "alertPQ", "clear", "", 0, 0);
}

int alertHeapSize() { return alertHeapCount; }

int alertHeapPeek() {
    return alertHeapCount > 0 ? alertHeap[0] : -1;
}

void alertHeapPush(int alertIndex) {
    if (alertIndex < 0 || alertIndex >= alertCount) return;
    if (alertHeapCount >= MAX_ALERTS) return;
    traceBegin("heap", "push");
    int i = alertHeapCount++;
    alertHeap[i] = alertIndex;
    trace("heap", "push", "insert", alerts[alertIndex].srcIp, i, alerts[alertIndex].severity);
    while (i > 0) {
        int p = (i - 1) / 2;
        trace("heap", "push", "compare", alerts[alertHeap[i]].srcIp, i, p);
        if (!alertComesFirst(alertHeap[i], alertHeap[p])) break;
        int tmp = alertHeap[i]; alertHeap[i] = alertHeap[p]; alertHeap[p] = tmp;
        trace("heap", "push", "swap", alerts[alertHeap[p]].srcIp, i, p);
        i = p;
    }
    traceEnd();
}

int alertHeapPop() {
    traceBegin("heap", "pop");
    if (alertHeapCount == 0) {
        trace("heap", "pop", "empty", "", 0, 0);
        traceEnd();
        return -1;
    }
    int top = alertHeap[0];
    alertHeap[0] = alertHeap[--alertHeapCount];
    trace("heap", "pop", "removeTop", alerts[top].srcIp, 0, alerts[top].severity);
    int i = 0;
    while (alertHeapCount > 0) {
        int left = 2 * i + 1, right = 2 * i + 2, best = i;
        if (left < alertHeapCount) {
            trace("heap", "pop", "compare", "", left, i);
            if (alertComesFirst(alertHeap[left], alertHeap[best])) best = left;
        }
        if (right < alertHeapCount) {
            trace("heap", "pop", "compare", "", right, best);
            if (alertComesFirst(alertHeap[right], alertHeap[best])) best = right;
        }
        if (best == i) break;
        int tmp = alertHeap[i]; alertHeap[i] = alertHeap[best]; alertHeap[best] = tmp;
        trace("heap", "pop", "swap", "", i, best);
        i = best;
    }
    traceEnd();
    return top;
}

void rebuildAlertHeap() {
    alertHeapClear();
    for (int i = 0; i < alertCount; i++)
        if (alerts[i].status == ALERT_OPEN) alertHeapPush(i);
}

// ---------------- max heap of RankItem (top IPs / volumes) ----------------
static bool rankComesFirst(const RankItem &a, const RankItem &b) {
    if (a.score != b.score) return a.score > b.score;
    return a.name < b.name;
}

static void rankSiftDown(RankItem heap[], int n, int i, const string &op) {
    while (true) {
        int left = 2 * i + 1, right = 2 * i + 2, best = i;
        if (left < n && rankComesFirst(heap[left], heap[best])) best = left;
        if (right < n && rankComesFirst(heap[right], heap[best])) best = right;
        if (best == i) break;
        trace("heap", op, "swap", heap[i].name, i, best);
        RankItem tmp = heap[i]; heap[i] = heap[best]; heap[best] = tmp;
        i = best;
    }
}

void maxHeapBuildRank(RankItem heap[], int n) {
    traceBegin("heap", "build");
    for (int i = n / 2 - 1; i >= 0; i--) rankSiftDown(heap, n, i, "build");
    traceEnd();
}

void maxHeapPushRank(RankItem heap[], int &n, RankItem item, int capacity) {
    if (n >= capacity) return;
    traceBegin("heap", "maxPush");
    int i = n++;
    heap[i] = item;
    trace("heap", "maxPush", "insert", item.name, i, item.score);
    while (i > 0) {
        int p = (i - 1) / 2;
        if (!rankComesFirst(heap[i], heap[p])) break;
        RankItem tmp = heap[i]; heap[i] = heap[p]; heap[p] = tmp;
        trace("heap", "maxPush", "swap", heap[p].name, i, p);
        i = p;
    }
    traceEnd();
}

RankItem maxHeapPopRank(RankItem heap[], int &n) {
    RankItem top;
    if (n <= 0) return top;
    traceBegin("heap", "maxPop");
    top = heap[0];
    heap[0] = heap[--n];
    if (n > 0) rankSiftDown(heap, n, 0, "maxPop");
    traceEnd();
    return top;
}

// ---------------- quick sort of RankItem (score desc, name asc) ----------------
static void quickSortRec(RankItem arr[], int low, int high) {
    if (low >= high) return;
    RankItem pivot = arr[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        trace("sort", "quick", "compare", arr[j].name, j, high);
        if (rankComesFirst(arr[j], pivot)) {
            i++;
            RankItem tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
            if (i != j) trace("sort", "quick", "swap", arr[i].name, i, j);
        }
    }
    RankItem tmp = arr[i + 1]; arr[i + 1] = arr[high]; arr[high] = tmp;
    trace("sort", "quick", "pivot", pivot.name, i + 1, pivot.score);
    quickSortRec(arr, low, i);
    quickSortRec(arr, i + 2, high);
}

void quickSortRanks(RankItem arr[], int low, int high) {
    traceBegin("sort", "quick");
    quickSortRec(arr, low, high);
    traceEnd();
}

// ---------------- insertion sort of alerts by severity ----------------
void insertionSortAlertIndices(int idx[], int n) {
    traceBegin("sort", "insertion");
    for (int i = 1; i < n; i++) {
        int key = idx[i];
        int j = i - 1;
        while (j >= 0 && alertComesFirst(key, idx[j])) {
            idx[j + 1] = idx[j];
            trace("sort", "insertion", "shift", alerts[key].srcIp, j, j + 1);
            j--;
        }
        idx[j + 1] = key;
        trace("sort", "insertion", "place", alerts[key].srcIp, j + 1, alerts[key].severity);
    }
    traceEnd();
}

// ---------------- analyst circular queue ----------------
static int analystRing[MAX_ANALYSTS];
static int analystFront = 0, analystRear = 0, analystRingCount = 0;

void analystRingInit() {
    analystFront = analystRear = analystRingCount = 0;
    traceBegin("circularqueue", "init");
    for (int i = 0; i < MAX_ANALYSTS; i++) {
        analystRing[analystRear] = i;
        analystRear = (analystRear + 1) % MAX_ANALYSTS;
        analystRingCount++;
        trace("circularqueue", "init", "enqueue", "analyst", analystRear, i);
    }
    traceEnd();
}

int analystRingSize() { return analystRingCount; }

// Dequeue the next analyst, then enqueue the same analyst at the rear.
int analystRingNext() {
    traceBegin("circularqueue", "next");
    if (analystRingCount == 0) {
        trace("circularqueue", "next", "empty", "", analystFront, -1);
        traceEnd();
        return -1;
    }
    int value = analystRing[analystFront];
    trace("circularqueue", "next", "dequeue", "analyst", analystFront, value);
    analystFront = (analystFront + 1) % MAX_ANALYSTS;
    analystRingCount--;

    analystRing[analystRear] = value;
    trace("circularqueue", "next", "enqueue", "analyst", analystRear, value);
    analystRear = (analystRear + 1) % MAX_ANALYSTS;
    if (analystRear == 0) trace("circularqueue", "next", "wrap", "", analystRear, value);
    analystRingCount++;
    traceEnd();
    return value;
}

// ---------------- investigation history stack ----------------
HistoryNode *historyTop = NULL;
int historyCount = 0;

void historyPush(const string &action, int alertId, int oldStatus, int newStatus,
                 int oldAnalyst, int newAnalyst, int oldResolvedTime, int newResolvedTime, int time) {
    HistoryNode *node = new HistoryNode();
    node->action = action;
    node->alertId = alertId;
    node->oldStatus = oldStatus;
    node->newStatus = newStatus;
    node->oldAnalyst = oldAnalyst;
    node->newAnalyst = newAnalyst;
    node->oldResolvedTime = oldResolvedTime;
    node->newResolvedTime = newResolvedTime;
    node->time = time;
    node->next = historyTop;
    historyTop = node;
    historyCount++;
    trace("stack", "history", "push", action, historyCount, alertId);
}

bool historyPop(HistoryNode &out) {
    if (!historyTop) {
        trace("stack", "history", "empty", "", 0, 0);
        return false;
    }
    HistoryNode *node = historyTop;
    out.action = node->action;
    out.alertId = node->alertId;
    out.oldStatus = node->oldStatus;
    out.newStatus = node->newStatus;
    out.oldAnalyst = node->oldAnalyst;
    out.newAnalyst = node->newAnalyst;
    out.oldResolvedTime = node->oldResolvedTime;
    out.newResolvedTime = node->newResolvedTime;
    out.time = node->time;
    out.next = NULL;
    historyTop = node->next;
    delete node;
    historyCount--;
    trace("stack", "history", "pop", out.action, historyCount, out.alertId);
    return true;
}

void historyClear() {
    while (historyTop) {
        HistoryNode *next = historyTop->next;
        delete historyTop;
        historyTop = next;
    }
    historyCount = 0;
}

// ===========================================================
//  DOUBLY LINKED LIST (event watch list)
//  Each node stores an event index plus prev/next pointers.
//  Unlike the singly linked lists above, a node can be removed
//  in O(1) without walking from the head again.
// ===========================================================

DNode *dllHead = NULL;
DNode *dllTail = NULL;
int dllCount = 0;

void dllClear() {
    DNode *p = dllHead;
    while (p) {
        DNode *next = p->next;
        delete p;
        p = next;
    }
    dllHead = dllTail = NULL;
    dllCount = 0;
}

DNode *dllFindByEventId(int eventId) {
    for (DNode *p = dllHead; p; p = p->next)
        if (events[p->eventIndex].id == eventId) return p;
    return NULL;
}

// A new node is only accepted for a real event that is not already watched.
static bool dllAcceptable(int eventIndex) {
    if (eventIndex < 0 || eventIndex >= eventCount) return false;
    return dllFindByEventId(events[eventIndex].id) == NULL;
}

DNode *dllInsertFront(int eventIndex) {
    if (!dllAcceptable(eventIndex)) return NULL;
    DNode *node = new DNode(eventIndex);
    node->next = dllHead;
    if (dllHead) dllHead->prev = node;
    else dllTail = node;
    dllHead = node;
    dllCount++;
    trace("dll", "insertFront", "link", events[eventIndex].srcIp, eventIndex, dllCount);
    return node;
}

DNode *dllInsertBack(int eventIndex) {
    if (!dllAcceptable(eventIndex)) return NULL;
    DNode *node = new DNode(eventIndex);
    node->prev = dllTail;
    if (dllTail) dllTail->next = node;
    else dllHead = node;
    dllTail = node;
    dllCount++;
    trace("dll", "insertBack", "link", events[eventIndex].srcIp, eventIndex, dllCount);
    return node;
}

DNode *dllInsertAfter(int targetEventId, int eventIndex) {
    DNode *target = dllFindByEventId(targetEventId);
    if (!target || !dllAcceptable(eventIndex)) return NULL;
    DNode *node = new DNode(eventIndex);
    node->prev = target;
    node->next = target->next;
    if (target->next) target->next->prev = node;
    else dllTail = node;
    target->next = node;
    dllCount++;
    trace("dll", "insertAfter", "link", events[eventIndex].srcIp, eventIndex, dllCount);
    return node;
}

DNode *dllInsertBefore(int targetEventId, int eventIndex) {
    DNode *target = dllFindByEventId(targetEventId);
    if (!target || !dllAcceptable(eventIndex)) return NULL;
    DNode *node = new DNode(eventIndex);
    node->next = target;
    node->prev = target->prev;
    if (target->prev) target->prev->next = node;
    else dllHead = node;
    target->prev = node;
    dllCount++;
    trace("dll", "insertBefore", "link", events[eventIndex].srcIp, eventIndex, dllCount);
    return node;
}

bool dllDeleteByEventId(int eventId) {
    DNode *p = dllFindByEventId(eventId);
    if (!p) return false;
    if (p->prev) p->prev->next = p->next;
    else dllHead = p->next;
    if (p->next) p->next->prev = p->prev;
    else dllTail = p->prev;
    trace("dll", "delete", "unlink", events[p->eventIndex].srcIp, p->eventIndex, dllCount - 1);
    delete p;
    dllCount--;
    return true;
}

int dllForward(int out[]) {
    int n = 0;
    for (DNode *p = dllHead; p && n < MAX_EVENTS; p = p->next) out[n++] = p->eventIndex;
    return n;
}

int dllBackward(int out[]) {
    int n = 0;
    for (DNode *p = dllTail; p && n < MAX_EVENTS; p = p->prev) out[n++] = p->eventIndex;
    return n;
}

// ---------------- default simulated topology ----------------
struct DefaultEdge { int a, b, latency; };

int initTopology() {
    clearGraph();
    for (int i = 0; i < deviceSeedCount(); i++) {
        string id, ip;
        int type;
        getDeviceSeed(i, id, ip, type);
        addDevice(id, ip, type);
    }
    // core, two edge switches with a cross-link, servers and workstations
    static const DefaultEdge edges[] = {
        {0, 1, 2}, {0, 2, 3}, {0, 14, 3}, {0, 15, 4},
        {1, 2, 6},
        {1, 3, 1}, {1, 4, 1}, {1, 5, 1}, {1, 13, 1},
        {1, 9, 2}, {1, 12, 3},
        {2, 6, 1}, {2, 7, 1}, {2, 8, 1},
        {2, 10, 2}, {2, 11, 2},
        {9, 10, 3},
        {14, 15, 5}
    };
    int n = sizeof(edges) / sizeof(edges[0]);
    for (int i = 0; i < n; i++)
        addLinkByIndex(edges[i].a, edges[i].b, edges[i].latency);
    return deviceCount;
}
