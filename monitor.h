#ifndef MONITOR_H
#define MONITOR_H

#include <string>
using namespace std;

// ---------------- limits ----------------
const int MAX_DEVICES = 20;
const int MAX_EVENTS = 1500;
const int MAX_ALERTS = 300;
const int HASH_SIZE = 101;
const int MAX_ANALYSTS = 5;
const int MINUTES_PER_DAY = 1440;
const int MINUTES_PER_WEEK = 7 * MINUTES_PER_DAY;

// ---------------- events ----------------
enum EventType {
    EV_LOGIN_FAIL = 0,
    EV_LOGIN_SUCCESS = 1,
    EV_CONNECTION = 2,
    EV_SERVICE_ACCESS = 3,
    EV_FILE_ACCESS = 4,
    EVENT_TYPE_COUNT = 5
};

enum Severity {
    SEV_LOW = 1,
    SEV_MEDIUM = 2,
    SEV_HIGH = 3,
    SEV_CRITICAL = 4
};

struct Event {
    int id;
    string srcIp, dstIp;
    string srcDevice, dstDevice;
    int time;               // minutes since Day 1 00:00
    int type;               // EventType
    string service;         // "http", "ssh", "sql", ... or ""
    int severity;           // Severity (1..4)
    Event() : id(0), time(0), type(0), severity(0) {}
};

extern Event events[MAX_EVENTS];
extern int eventCount;

// Device templates the generator and topology both use.
int deviceSeedCount();
void getDeviceSeed(int i, string &id, string &ip, int &type);

// ---------------- network graph ----------------
enum DeviceType {
    DEV_ROUTER = 0,
    DEV_SWITCH = 1,
    DEV_WORKSTATION = 2,
    DEV_SERVER = 3
};

struct AdjNode;

struct Device {
    string id;
    string ip;
    int type;
    bool online;            // false = simulated failure
    AdjNode *head;
    Device() : type(0), online(true), head(NULL) {}
};

struct AdjNode {
    int to;                 // index into devices[]
    int latency;            // simulated link cost in ms
    bool active;            // false = simulated link cut
    AdjNode *next;
    AdjNode() : to(0), latency(0), active(true), next(NULL) {}
};

extern Device devices[MAX_DEVICES];
extern int deviceCount;

int initTopology();                                  // default simulated network
void clearGraph();
const char *deviceTypeName(int type);
int findDevice(const string &id);
int findDeviceByIp(const string &ip);
int addDevice(const string &id, const string &ip, int type);
bool removeDevice(const string &id);
bool addLink(const string &a, const string &b, int latency);
bool addLinkByIndex(int a, int b, int latency);
bool removeLink(const string &a, const string &b);
bool setLinkActive(const string &a, const string &b, bool up);
void setDeviceOnline(int index, bool online);
int onlineDeviceCount();

// Traversals. Arrays are sized MAX_DEVICES and filled by the functions.
int graphBfs(int src, int hops[], int parent[], int order[]);
int graphDfs(int src, int order[], int parent[]);
int graphDijkstra(int src, int dist[], int parent[], int order[]);
int graphPrim(int start, int mstU[], int mstV[], int mstW[]);
string buildPath(int src, int dst, const int parent[]);

// ---------------- event management ----------------
int generateEvents(int count);      // fills events[], returns number added
void resetEvents();
void enqueueAllEvents();
int processEventQueue();            // dequeue -> hash index + AVL index
const char *eventTypeName(int type);
const char *severityName(int severity);

// ---------------- linked event lists ----------------
struct EventPtr {
    int eventIndex;
    EventPtr *next;
    EventPtr(int idx = 0) : eventIndex(idx), next(NULL) {}
};

// ---------------- hash table (separate chaining) ----------------
struct HashEntry {
    string key;                 // IP address
    EventPtr *events;           // all events where this IP is source or destination
    int alertCount;
    HashEntry *next;            // next entry in the same bucket
    HashEntry() : events(NULL), alertCount(0), next(NULL) {}
};

extern HashEntry *hashTable[HASH_SIZE];
extern int hashEntryCount;

int hashIpIndex(const string &ip);
void hashClear();
void hashInsertEvent(const string &ip, int eventIndex);
HashEntry *hashFind(const string &ip);
int hashEventCount(const string &ip);
int hashRemoveIp(const string &ip);
void hashAddAlert(const string &ip);
int hashMaxChainLength();
int hashUsedBuckets();
void hashClearAlertCounts();

// ---------------- time-indexed AVL tree ----------------
// One node per distinct timestamp. Equal timestamps share the node
// and each event is kept in the node's linked event list.
struct TimeNode {
    int time;
    int height;
    EventPtr *events;
    TimeNode *left, *right;
    explicit TimeNode(int t) : time(t), height(0), events(NULL), left(NULL), right(NULL) {}
};

extern TimeNode *avlRoot;
extern int avlNodes;

int avlHeight(TimeNode *n);
int avlBalance(TimeNode *n);
void avlClear();
void avlInsert(int time, int eventIndex);
bool avlRemove(int time, int eventIndex);
TimeNode *avlFindTime(int time);
int avlRange(int t1, int t2, int out[]);       // in-order, returns event count
int avlNodeCount();

// ---------------- event queue (linked) ----------------
struct QueueNode {
    int eventIndex;
    QueueNode *next;
    explicit QueueNode(int idx) : eventIndex(idx), next(NULL) {}
};

extern QueueNode *queueFront;
extern QueueNode *queueRear;
extern int queueCount;

void queueClear();
void enqueueEvent(int eventIndex);
int dequeueEvent();                            // -1 when empty
int queueSize();

// ---------------- sorting and searching ----------------
void mergeSortEvents();                        // by time, then id
int lowerBoundTime(int minute);                // binary search over events[]
int upperBoundTime(int minute);
int linearSearchEventById(int id);             // linear search over events[]

// ---------------- trie (IP-prefix matching) ----------------
const int TRIE_ALPHA = 12;                     // 0-9, '.', ':'

struct TrieNode {
    TrieNode *child[TRIE_ALPHA];
    bool isEnd;
    TrieNode() : isEnd(false) {
        for (int i = 0; i < TRIE_ALPHA; i++) child[i] = NULL;
    }
};

extern TrieNode *ipTrie;                       // every IP observed in events
extern TrieNode *suspiciousTrie;               // suspicious IPs / prefixes

void trieClear(TrieNode *&root);
bool trieInsert(TrieNode *&root, const string &key);
bool trieContainsPrefix(TrieNode *root, const string &key);   // stored key is a prefix of key
int triePrefixSearch(TrieNode *root, const string &prefix, string out[], int maxOut);
bool trieRemove(TrieNode *&root, const string &key);
int trieNodeCount(TrieNode *root);
int trieKeyCount(TrieNode *root);

// ---------------- rules and alerts ----------------
const int RULE_COUNT = 6;
const int MAX_INDICATORS = 30;

enum AlertStatus {
    ALERT_OPEN = 0,
    ALERT_INVESTIGATING = 1,
    ALERT_RESOLVED = 2,
    ALERT_FALSE_POSITIVE = 3
};

struct Rule {
    int id;
    string name;
    string description;
    int threshold;              // 0 = no threshold (rule needs one event)
    int window;                 // minutes, used when threshold > 0
    int severity;
    bool enabled;
    Rule() : id(0), threshold(0), window(0), severity(1), enabled(true) {}
};

struct Alert {
    int id, eventId, eventIndex;
    string srcIp;
    int ruleId;                 // 1..RULE_COUNT
    int severity;
    int time;                   // event time (used for PQ ordering and duplicate window)
    int status;
    int analyst;                // index into analysts[] or -1
    int raisedTime;             // simulation clock when the alert was raised
    int resolvedTime;           // simulation clock when closed, -1 while open
    Alert() : id(0), eventId(0), eventIndex(-1), ruleId(0), severity(0), time(0),
              status(ALERT_OPEN), analyst(-1), raisedTime(0), resolvedTime(-1) {}
};

extern Rule rules[RULE_COUNT];
extern int duplicateInterval;               // minutes, 0 = only same timestamp
extern string suspiciousList[MAX_INDICATORS];
extern int suspiciousCount;
extern string analysts[MAX_ANALYSTS];
extern Alert alerts[MAX_ALERTS];
extern int alertCount;
extern int suppressedAlertCount;
extern int simNow;                          // simulated analyst clock in minutes

void initDetection();
void resetRules();
void resetAlertSystem();
bool isSuspiciousSource(const string &ip);
bool isRestrictedService(const string &service);
int addSuspiciousIndicator(const string &ind);
bool removeSuspiciousIndicator(const string &ind);
int runDetection();
const char *alertStatusName(int status);
int alertIndexById(int id);

// priority queue over alerts (min-heap ordered by "comes first")
void alertHeapClear();
void alertHeapPush(int alertIndex);
int alertHeapPop();
int alertHeapPeek();
int alertHeapSize();
void rebuildAlertHeap();

int processNextAlert();                     // pop top, assign analyst, Investigating
bool updateAlertStatus(int alertIndex, int newStatus);
bool undoLastAlertAction();

// ---------------- ranking, sorts, analyst ring, history stack ----------------
struct RankItem {
    string name;
    int score;
    RankItem() : score(0) {}
    RankItem(const string &n, int s) : name(n), score(s) {}
};

void maxHeapBuildRank(RankItem heap[], int n);
void maxHeapPushRank(RankItem heap[], int &n, RankItem item, int capacity);
RankItem maxHeapPopRank(RankItem heap[], int &n);
void quickSortRanks(RankItem arr[], int low, int high);        // score desc, name asc
void insertionSortAlertIndices(int idx[], int n);              // severity desc, time asc, id asc

void analystRingInit();
int analystRingNext();                     // round-robin: returns analyst index or -1
int analystRingSize();

struct HistoryNode {
    string action;
    int alertId, oldStatus, newStatus;
    int oldAnalyst, newAnalyst;
    int oldResolvedTime, newResolvedTime;
    int oldSimNow, newSimNow;
    int time;
    HistoryNode *next;
    HistoryNode() : alertId(0), oldStatus(0), newStatus(0), oldAnalyst(-1), newAnalyst(-1),
                    oldResolvedTime(-1), newResolvedTime(-1), oldSimNow(0), newSimNow(0),
                    time(0), next(NULL) {}
};

extern HistoryNode *historyTop;
extern int historyCount;

void historyPush(const string &action, int alertId, int oldStatus, int newStatus,
                 int oldAnalyst, int newAnalyst, int oldResolvedTime, int newResolvedTime,
                 int oldSimNow, int newSimNow, int time);
bool historyPop(HistoryNode &out);
void historyClear();

// ---------------- doubly linked list ----------------
// A watch list of event indices. Each node knows both neighbours,
// so the list can be walked forward and backward and a node can be
// unlinked in O(1) once it has been found.
struct DNode {
    int eventIndex;
    DNode *prev;
    DNode *next;
    explicit DNode(int idx) : eventIndex(idx), prev(NULL), next(NULL) {}
};

extern DNode *dllHead;
extern DNode *dllTail;
extern int dllCount;

void dllClear();
DNode *dllInsertFront(int eventIndex);
DNode *dllInsertBack(int eventIndex);
DNode *dllInsertAfter(int targetEventId, int eventIndex);
DNode *dllInsertBefore(int targetEventId, int eventIndex);
bool dllDeleteByEventId(int eventId);
DNode *dllFindByEventId(int eventId);
int dllForward(int out[]);
int dllBackward(int out[]);

// ---------------- investigation and analytics ----------------
int collectEventsForIp(const string &ip, int out[]);            // chronological
int collectSuspiciousTimeline(int out[]);                       // AVL order, suspicious only
int topAlertIps(RankItem out[], int maxOut);                    // max heap, count desc
int rankDeviceVolumes(RankItem out[]);                          // quick sort, count desc
void alertSeverityCounts(int counts[5]);
void alertRuleCounts(int counts[RULE_COUNT]);
void hourlyActivity(int counts[24]);
int averageResolutionMinutes();                                 // -1 if none resolved
int sortedAlertsBySeverity(int out[]);                          // insertion sort, returns count

// ---------------- reports and persistence ----------------
bool writeIncidentReport(const string &ip, string &fileName);
bool writeDailyReport(int day, string &fileName);
bool writeWeeklyReport(string &fileName);
bool saveAll(string &message);
bool loadAll(string &message);
void rebuildIndexesFromEvents();

#endif
