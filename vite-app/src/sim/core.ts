// Sentinel Grid - TypeScript port of the Phase 1 C++ core.
//
// Same simulated network, same seed, same rules and the same hand-written data
// structures (chaining hash, time-indexed AVL, tries, FIFO queue, heaps, ring,
// history stack, merge/quick/insertion sorts, linear/binary searches). The C++
// version remains the graded console artifact; this port powers the web GUI.

// ============================== constants =================================
export const MAX_DEVICES = 20;
export const MAX_EVENTS = 1500;
export const MAX_ALERTS = 300;
export const HASH_SIZE = 101;
export const MAX_ANALYSTS = 5;
export const MINUTES_PER_DAY = 1440;
export const MINUTES_PER_WEEK = 7 * MINUTES_PER_DAY;

export const EV_LOGIN_FAIL = 0;
export const EV_LOGIN_SUCCESS = 1;
export const EV_CONNECTION = 2;
export const EV_SERVICE_ACCESS = 3;
export const EV_FILE_ACCESS = 4;
export const EVENT_TYPE_COUNT = 5;

export const SEV_LOW = 1;
export const SEV_MEDIUM = 2;
export const SEV_HIGH = 3;
export const SEV_CRITICAL = 4;

export const DEV_ROUTER = 0;
export const DEV_SWITCH = 1;
export const DEV_WORKSTATION = 2;
export const DEV_SERVER = 3;

export const ALERT_OPEN = 0;
export const ALERT_INVESTIGATING = 1;
export const ALERT_RESOLVED = 2;
export const ALERT_FALSE_POSITIVE = 3;

export const RULE_COUNT = 6;
export const MAX_INDICATORS = 30;
export const TRIE_ALPHA = 12;

// ================================ types ===================================
export interface Event {
  id: number;
  srcIp: string;
  dstIp: string;
  srcDevice: string;
  dstDevice: string;
  time: number; // minutes since Day 1 00:00
  type: number;
  service: string;
  severity: number;
}

export interface AdjNode {
  to: number;
  latency: number;
  active: boolean;
  next: AdjNode | null;
}

export interface Device {
  id: string;
  ip: string;
  type: number;
  online: boolean;
  head: AdjNode | null;
}

export interface EventPtr {
  eventIndex: number;
  next: EventPtr | null;
}

export interface HashEntry {
  key: string;
  events: EventPtr | null;
  alertCount: number;
  next: HashEntry | null;
}

export interface TimeNode {
  time: number;
  height: number;
  events: EventPtr | null;
  left: TimeNode | null;
  right: TimeNode | null;
}

export interface QueueNode {
  eventIndex: number;
  next: QueueNode | null;
}

export interface TrieNode {
  child: (TrieNode | null)[];
  isEnd: boolean;
}

export interface Rule {
  id: number;
  name: string;
  description: string;
  threshold: number;
  window: number;
  severity: number;
  enabled: boolean;
}

export interface Alert {
  id: number;
  eventId: number;
  eventIndex: number;
  srcIp: string;
  ruleId: number;
  severity: number;
  time: number;
  status: number;
  analyst: number;
  raisedTime: number;
  resolvedTime: number;
}

export interface RankItem {
  name: string;
  score: number;
}

export interface HistoryNode {
  action: string;
  alertId: number;
  oldStatus: number;
  newStatus: number;
  oldAnalyst: number;
  newAnalyst: number;
  oldResolvedTime: number;
  newResolvedTime: number;
  time: number;
  next: HistoryNode | null;
}

// ================================ state ===================================
// One mutable object mirrors the C++ globals. The React store notifies
// subscribers after every mutating action.
export const state = {
  // topology
  devices: [] as Device[],
  // events
  events: [] as Event[],
  // hash table
  hashTable: new Array<HashEntry | null>(HASH_SIZE).fill(null),
  hashEntryCount: 0,
  // time AVL
  avlRoot: null as TimeNode | null,
  avlNodes: 0,
  // FIFO queue
  queueFront: null as QueueNode | null,
  queueRear: null as QueueNode | null,
  queueCount: 0,
  // tries
  ipTrie: null as TrieNode | null,
  suspiciousTrie: null as TrieNode | null,
  // detection
  rules: [] as Rule[],
  duplicateInterval: 5,
  suspiciousList: [] as string[],
  analysts: ["Ayesha Khan", "Bilal Ahmed", "Sara Iqbal", "Usman Tariq", "Hina Raza"],
  alerts: [] as Alert[],
  suppressedAlertCount: 0,
  simNow: 0,
  // alert priority queue (indices into alerts)
  alertHeap: [] as number[],
  // analyst circular queue
  analystRing: [0, 1, 2, 3, 4],
  analystFront: 0,
  analystRear: 0,
  analystRingCount: 0,
  // history stack
  historyTop: null as HistoryNode | null,
  historyCount: 0,
  // deterministic RNG
  rngState: 20261223,
};

// ================================= RNG ====================================
export function resetRng(): void {
  state.rngState = 20261223;
}

export function nextRand(): number {
  // 32-bit LCG, exactly like the C++ unsigned arithmetic (Math.imul keeps the
  // low 32 bits exact; plain multiplication would lose precision above 2^53).
  state.rngState = (Math.imul(state.rngState, 1103515245) + 12345) >>> 0;
  return (state.rngState >>> 16) & 0x7fff;
}

export function randIn(low: number, high: number): number {
  return low + (nextRand() % (high - low + 1));
}

// ============================ device seeds ================================
export interface DeviceSeed {
  id: string;
  ip: string;
  type: number;
}

export const DEVICE_SEEDS: DeviceSeed[] = [
  { id: "core-router", ip: "10.0.0.1", type: DEV_ROUTER },
  { id: "edge-switch-1", ip: "10.0.0.2", type: DEV_SWITCH },
  { id: "edge-switch-2", ip: "10.0.0.3", type: DEV_SWITCH },
  { id: "ws-01", ip: "10.0.1.11", type: DEV_WORKSTATION },
  { id: "ws-02", ip: "10.0.1.12", type: DEV_WORKSTATION },
  { id: "ws-03", ip: "10.0.1.13", type: DEV_WORKSTATION },
  { id: "ws-04", ip: "10.0.1.14", type: DEV_WORKSTATION },
  { id: "ws-05", ip: "10.0.1.15", type: DEV_WORKSTATION },
  { id: "ws-06", ip: "10.0.1.16", type: DEV_WORKSTATION },
  { id: "web-server", ip: "10.0.2.10", type: DEV_SERVER },
  { id: "db-server", ip: "10.0.2.20", type: DEV_SERVER },
  { id: "file-server", ip: "10.0.2.30", type: DEV_SERVER },
  { id: "mail-server", ip: "10.0.2.40", type: DEV_SERVER },
  { id: "admin-pc", ip: "10.0.1.5", type: DEV_WORKSTATION },
  { id: "dns-server", ip: "10.0.2.50", type: DEV_SERVER },
  { id: "backup-server", ip: "10.0.2.60", type: DEV_SERVER },
];

export const WORKSTATIONS = [3, 4, 5, 6, 7, 8, 13];
export const SERVERS = [9, 10, 11, 12, 14, 15];

export function deviceSeedCount(): number {
  return DEVICE_SEEDS.length;
}

export function getDeviceSeed(i: number): DeviceSeed | null {
  return i >= 0 && i < DEVICE_SEEDS.length ? DEVICE_SEEDS[i] : null;
}

// ============================== topology ==================================
export function deviceTypeName(type: number): string {
  switch (type) {
    case DEV_ROUTER: return "Router";
    case DEV_SWITCH: return "Switch";
    case DEV_WORKSTATION: return "Workstation";
    case DEV_SERVER: return "Server";
  }
  return "Unknown";
}

export function clearGraph(): void {
  state.devices = [];
}

export function findDevice(id: string): number {
  return state.devices.findIndex((d) => d.id === id);
}

export function findDeviceByIp(ip: string): number {
  return state.devices.findIndex((d) => d.ip === ip);
}

function hasBlankChar(s: string): boolean {
  return /[ \t\r\n]/.test(s);
}

export function addDevice(id: string, ip: string, type: number): number {
  if (!id || !ip || hasBlankChar(id) || hasBlankChar(ip)) return -1;
  if (type < DEV_ROUTER || type > DEV_SERVER) return -1;
  if (findDevice(id) !== -1) return -1;
  if (findDeviceByIp(ip) !== -1) return -1;
  if (state.devices.length >= MAX_DEVICES) return -1;
  state.devices.push({ id, ip, type, online: true, head: null });
  return state.devices.length - 1;
}

function removeAdjNodes(from: number, to: number): number {
  let removed = 0;
  let prev: AdjNode | null = null;
  let p = state.devices[from].head;
  while (p) {
    const next = p.next;
    if (p.to === to) {
      if (prev) prev.next = next;
      else state.devices[from].head = next;
      removed++;
    } else {
      prev = p;
    }
    p = next;
  }
  return removed;
}

export function removeDevice(id: string): boolean {
  const idx = findDevice(id);
  if (idx === -1) return false;
  state.devices[idx].head = null;
  for (let i = 0; i < state.devices.length; i++) {
    if (i === idx) continue;
    removeAdjNodes(i, idx);
    for (let n = state.devices[i].head; n; n = n.next) if (n.to > idx) n.to--;
  }
  state.devices.splice(idx, 1);
  return true;
}

export function addLinkByIndex(a: number, b: number, latency: number): boolean {
  if (a < 0 || a >= state.devices.length || b < 0 || b >= state.devices.length) return false;
  if (a === b || latency <= 0) return false;
  for (let n = state.devices[a].head; n; n = n.next) if (n.to === b) return false;
  state.devices[a].head = { to: b, latency, active: true, next: state.devices[a].head };
  state.devices[b].head = { to: a, latency, active: true, next: state.devices[b].head };
  return true;
}

export function addLink(a: string, b: string, latency: number): boolean {
  const u = findDevice(a);
  const v = findDevice(b);
  if (u === -1 || v === -1) return false;
  return addLinkByIndex(u, v, latency);
}

export function removeLink(a: string, b: string): boolean {
  const u = findDevice(a);
  const v = findDevice(b);
  if (u === -1 || v === -1 || u === v) return false;
  return removeAdjNodes(u, v) + removeAdjNodes(v, u) > 0;
}

export function setLinkActive(a: string, b: string, up: boolean): boolean {
  const u = findDevice(a);
  const v = findDevice(b);
  if (u === -1 || v === -1 || u === v) return false;
  let foundUV = false;
  let foundVU = false;
  for (let n = state.devices[u].head; n; n = n.next) if (n.to === v) { n.active = up; foundUV = true; }
  for (let n = state.devices[v].head; n; n = n.next) if (n.to === u) { n.active = up; foundVU = true; }
  return foundUV && foundVU;
}

export function linkIsActive(u: number, v: number): boolean {
  for (let n = state.devices[u].head; n; n = n.next) if (n.to === v) return n.active;
  return true;
}

export function setDeviceOnline(index: number, online: boolean): void {
  if (index < 0 || index >= state.devices.length) return;
  state.devices[index].online = online;
}

export function onlineDeviceCount(): number {
  return state.devices.filter((d) => d.online).length;
}

// ---------------- traversals ----------------
export function graphBfs(src: number, hops: number[], parent: number[], order: number[]): number {
  for (let i = 0; i < state.devices.length; i++) { hops[i] = -1; parent[i] = -1; }
  if (src < 0 || src >= state.devices.length || !state.devices[src].online) return 0;
  const q: number[] = [];
  let front = 0;
  let count = 0;
  hops[src] = 0;
  q.push(src);
  while (front < q.length) {
    const u = q[front++];
    order[count++] = u;
    for (let e = state.devices[u].head; e; e = e.next) {
      const v = e.to;
      if (!e.active || !state.devices[v].online) continue;
      if (hops[v] === -1) {
        hops[v] = hops[u] + 1;
        parent[v] = u;
        q.push(v);
      }
    }
  }
  return count;
}

function dfsVisit(u: number, depth: number, parent: number[], order: number[], counter: { count: number }): void {
  order[counter.count++] = u;
  for (let e = state.devices[u].head; e; e = e.next) {
    const v = e.to;
    if (!e.active || !state.devices[v].online) continue;
    if (parent[v] === -2) {
      parent[v] = u;
      dfsVisit(v, depth + 1, parent, order, counter);
    }
  }
}

export function graphDfs(src: number, order: number[], parent: number[]): number {
  for (let i = 0; i < state.devices.length; i++) parent[i] = -2;
  if (src < 0 || src >= state.devices.length || !state.devices[src].online) return 0;
  parent[src] = -1;
  const counter = { count: 0 };
  dfsVisit(src, 0, parent, order, counter);
  return counter.count;
}

export function graphDijkstra(src: number, dist: number[], parent: number[], order: number[]): number {
  const n = state.devices.length;
  const done: boolean[] = new Array(n).fill(false);
  for (let i = 0; i < n; i++) { dist[i] = -1; parent[i] = -1; }
  if (src < 0 || src >= n || !state.devices[src].online) return 0;
  dist[src] = 0;
  let count = 0;
  for (let step = 0; step < n; step++) {
    let u = -1;
    for (let i = 0; i < n; i++)
      if (!done[i] && state.devices[i].online && dist[i] !== -1 && (u === -1 || dist[i] < dist[u])) u = i;
    if (u === -1) break;
    done[u] = true;
    order[count++] = u;
    for (let e = state.devices[u].head; e; e = e.next) {
      const v = e.to;
      if (!e.active || !state.devices[v].online || done[v]) continue;
      const nd = dist[u] + e.latency;
      if (dist[v] === -1 || nd < dist[v]) { dist[v] = nd; parent[v] = u; }
    }
  }
  return count;
}

export function graphPrim(start: number, mstU: number[], mstV: number[], mstW: number[]): number {
  const n = state.devices.length;
  if (start < 0 || start >= n || !state.devices[start].online) return 0;
  const used: boolean[] = new Array(n).fill(false);
  const minCost: number[] = new Array(n).fill(-1);
  const parent: number[] = new Array(n).fill(-1);
  minCost[start] = 0;
  let edgeCount = 0;
  for (let step = 0; step < n; step++) {
    let u = -1;
    for (let i = 0; i < n; i++)
      if (!used[i] && state.devices[i].online && minCost[i] !== -1 && (u === -1 || minCost[i] < minCost[u])) u = i;
    if (u === -1) break;
    used[u] = true;
    if (parent[u] !== -1) {
      mstU[edgeCount] = parent[u];
      mstV[edgeCount] = u;
      mstW[edgeCount] = minCost[u];
      edgeCount++;
    }
    for (let e = state.devices[u].head; e; e = e.next) {
      const v = e.to;
      if (!e.active || !state.devices[v].online || used[v]) continue;
      if (minCost[v] === -1 || e.latency < minCost[v]) { minCost[v] = e.latency; parent[v] = u; }
    }
  }
  return edgeCount;
}

function appendPath(v: number, src: number, parent: number[], parts: string[]): boolean {
  if (v === src) { parts.push(state.devices[v].id); return true; }
  if (v < 0 || v >= state.devices.length || parent[v] < 0) return false;
  if (!appendPath(parent[v], src, parent, parts)) return false;
  parts.push(state.devices[v].id);
  return true;
}

export function buildPath(src: number, dst: number, parent: number[]): string {
  if (src < 0 || src >= state.devices.length || dst < 0 || dst >= state.devices.length) return "";
  const parts: string[] = [];
  if (!appendPath(dst, src, parent, parts)) return "";
  return parts.join(" -> ");
}

// ---------------- default topology ----------------
export function initTopology(): number {
  clearGraph();
  for (const seed of DEVICE_SEEDS) addDevice(seed.id, seed.ip, seed.type);
  const edges: Array<[number, number, number]> = [
    [0, 1, 2], [0, 2, 3], [0, 14, 3], [0, 15, 4],
    [1, 2, 6],
    [1, 3, 1], [1, 4, 1], [1, 5, 1], [1, 13, 1],
    [1, 9, 2], [1, 12, 3],
    [2, 6, 1], [2, 7, 1], [2, 8, 1],
    [2, 10, 2], [2, 11, 2],
    [9, 10, 3],
    [14, 15, 5],
  ];
  for (const [a, b, w] of edges) addLinkByIndex(a, b, w);
  return state.devices.length;
}

export function undirectedLinkCount(): number {
  let links = 0;
  for (let i = 0; i < state.devices.length; i++)
    for (let n = state.devices[i].head; n; n = n.next) if (i < n.to) links++;
  return links;
}

// =============================== hash table ===============================
// Separate chaining: HASH_SIZE buckets, each a linked list of HashEntry.

export function hashIpIndex(ip: string): number {
  let h = 5381;
  for (let i = 0; i < ip.length; i++) h = (Math.imul(h, 33) + ip.charCodeAt(i)) >>> 0;
  return h % HASH_SIZE;
}

export function hashClear(): void {
  state.hashTable.fill(null);
  state.hashEntryCount = 0;
}

export function hashInsertEvent(ip: string, eventIndex: number): void {
  const b = hashIpIndex(ip);
  let e = state.hashTable[b];
  while (e && e.key !== ip) e = e.next;
  if (!e) {
    e = { key: ip, events: null, alertCount: 0, next: state.hashTable[b] };
    state.hashTable[b] = e;
    state.hashEntryCount++;
  }
  for (let p = e.events; p; p = p.next) if (p.eventIndex === eventIndex) return;
  e.events = { eventIndex, next: e.events }; // head insert, O(1)
}

export function hashFind(ip: string): HashEntry | null {
  const b = hashIpIndex(ip);
  for (let e = state.hashTable[b]; e; e = e.next) if (e.key === ip) return e;
  return null;
}

export function hashEventCount(ip: string): number {
  const e = hashFind(ip);
  let n = 0;
  if (e) for (let p = e.events; p; p = p.next) n++;
  return n;
}

export function hashRemoveIp(ip: string): number {
  const b = hashIpIndex(ip);
  let prev: HashEntry | null = null;
  let e = state.hashTable[b];
  while (e && e.key !== ip) { prev = e; e = e.next; }
  if (!e) return 0;
  let removed = 0;
  for (let p = e.events; p; p = p.next) removed++;
  if (prev) prev.next = e.next;
  else state.hashTable[b] = e.next;
  state.hashEntryCount--;
  return removed;
}

export function hashAddAlert(ip: string): void {
  const b = hashIpIndex(ip);
  let e = state.hashTable[b];
  while (e && e.key !== ip) e = e.next;
  if (!e) {
    e = { key: ip, events: null, alertCount: 0, next: state.hashTable[b] };
    state.hashTable[b] = e;
    state.hashEntryCount++;
  }
  e.alertCount++;
}

export function hashClearAlertCounts(): void {
  for (const e of state.hashTable) for (let p = e; p; p = p.next) p.alertCount = 0;
}

export function hashMaxChainLength(): number {
  let best = 0;
  for (let b = 0; b < HASH_SIZE; b++) {
    let len = 0;
    for (let e = state.hashTable[b]; e; e = e.next) len++;
    if (len > best) best = len;
  }
  return best;
}

export function hashUsedBuckets(): number {
  let used = 0;
  for (let b = 0; b < HASH_SIZE; b++) if (state.hashTable[b]) used++;
  return used;
}

// ========================= time-indexed AVL tree ==========================
// One node per distinct timestamp; events sharing a minute hang off a list.

export function avlHeight(n: TimeNode | null): number {
  return n ? n.height : -1;
}

export function avlBalance(n: TimeNode | null): number {
  return n ? avlHeight(n.left) - avlHeight(n.right) : 0;
}

function updateHeight(n: TimeNode): void {
  const l = avlHeight(n.left);
  const r = avlHeight(n.right);
  n.height = 1 + (l > r ? l : r);
}

function rotateRightTree(root: TimeNode): TimeNode {
  const newRoot = root.left as TimeNode;
  root.left = newRoot.right;
  newRoot.right = root;
  updateHeight(root);
  updateHeight(newRoot);
  return newRoot;
}

function rotateLeftTree(root: TimeNode): TimeNode {
  const newRoot = root.right as TimeNode;
  root.right = newRoot.left;
  newRoot.left = root;
  updateHeight(root);
  updateHeight(newRoot);
  return newRoot;
}

function rebalanceTree(root: TimeNode): TimeNode {
  updateHeight(root);
  const bf = avlBalance(root);
  if (bf > 1) {
    if (avlBalance(root.left) < 0) root.left = rotateLeftTree(root.left as TimeNode);
    return rotateRightTree(root);
  }
  if (bf < -1) {
    if (avlBalance(root.right) > 0) root.right = rotateRightTree(root.right as TimeNode);
    return rotateLeftTree(root);
  }
  return root;
}

function insertTimeNode(root: TimeNode | null, time: number, eventIndex: number): TimeNode {
  if (!root) {
    state.avlNodes++;
    return { time, height: 0, events: { eventIndex, next: null }, left: null, right: null };
  }
  if (time < root.time) root.left = insertTimeNode(root.left, time, eventIndex);
  else if (time > root.time) root.right = insertTimeNode(root.right, time, eventIndex);
  else {
    // same timestamp: keep the node, store the event in its linked list
    root.events = { eventIndex, next: root.events };
    return root;
  }
  return rebalanceTree(root);
}

export function avlInsert(time: number, eventIndex: number): void {
  state.avlRoot = insertTimeNode(state.avlRoot, time, eventIndex);
}

function minTimeNode(n: TimeNode): TimeNode {
  while (n.left) n = n.left;
  return n;
}

function removeEventFromList(list: EventPtr | null, eventIndex: number): { head: EventPtr | null; removed: boolean } {
  if (!list) return { head: null, removed: false };
  if (list.eventIndex === eventIndex) return { head: list.next, removed: true };
  const rest = removeEventFromList(list.next, eventIndex);
  list.next = rest.head;
  return { head: list, removed: rest.removed };
}

function removeMinNode(root: TimeNode): TimeNode | null {
  if (!root.left) return root.right;
  root.left = removeMinNode(root.left);
  return rebalanceTree(root);
}

function removeTimeNode(root: TimeNode | null, time: number, eventIndex: number, flag: { removed: boolean }): TimeNode | null {
  if (!root) return null;
  if (time < root.time) root.left = removeTimeNode(root.left, time, eventIndex, flag);
  else if (time > root.time) root.right = removeTimeNode(root.right, time, eventIndex, flag);
  else {
    const res = removeEventFromList(root.events, eventIndex);
    root.events = res.head;
    if (!res.removed) return root;
    flag.removed = true;
    if (root.events) return root; // node still holds other events
    if (!root.left || !root.right) {
      state.avlNodes--;
      return root.left ?? root.right;
    }
    const succ = minTimeNode(root.right);
    root.time = succ.time;
    root.events = succ.events;
    root.right = removeMinNode(root.right);
    state.avlNodes--;
  }
  return rebalanceTree(root);
}

export function avlRemove(time: number, eventIndex: number): boolean {
  const flag = { removed: false };
  state.avlRoot = removeTimeNode(state.avlRoot, time, eventIndex, flag);
  return flag.removed;
}

export function avlFindTime(time: number): TimeNode | null {
  let p = state.avlRoot;
  while (p) {
    if (time < p.time) p = p.left;
    else if (time > p.time) p = p.right;
    else return p;
  }
  return null;
}

export function avlClear(): void {
  state.avlRoot = null;
  state.avlNodes = 0;
}

export function avlNodeCount(): number {
  let n = 0;
  const walk = (node: TimeNode | null) => {
    if (!node) return;
    n++;
    walk(node.left);
    walk(node.right);
  };
  walk(state.avlRoot);
  return n;
}

function rangeCollect(n: TimeNode | null, lo: number, hi: number, out: number[], limit: number): void {
  if (!n || out.length >= limit) return;
  if (n.time > lo) rangeCollect(n.left, lo, hi, out, limit);
  if (n.time >= lo && n.time <= hi) {
    for (let p = n.events; p && out.length < limit; p = p.next) out.push(p.eventIndex);
  }
  if (n.time < hi) rangeCollect(n.right, lo, hi, out, limit);
}

export function avlRange(t1: number, t2: number, limit = MAX_EVENTS): number[] {
  if (t1 > t2) { const tmp = t1; t1 = t2; t2 = tmp; }
  const out: number[] = [];
  rangeCollect(state.avlRoot, t1, t2, out, limit);
  return out;
}

// ============================ linked FIFO queue ============================

export function queueClear(): void {
  state.queueFront = null;
  state.queueRear = null;
  state.queueCount = 0;
}

export function enqueueEvent(eventIndex: number): void {
  const node: QueueNode = { eventIndex, next: null };
  if (!state.queueRear) state.queueFront = state.queueRear = node;
  else { state.queueRear.next = node; state.queueRear = node; }
  state.queueCount++;
}

export function dequeueEvent(): number {
  if (!state.queueFront) return -1;
  const node = state.queueFront;
  const idx = node.eventIndex;
  state.queueFront = node.next;
  if (!state.queueFront) state.queueRear = null;
  state.queueCount--;
  return idx;
}

export function queueSize(): number {
  return state.queueCount;
}

// ======================= merge sort / binary search =======================

function mergeRange(left: number, mid: number, right: number): void {
  const buf: Event[] = [];
  let i = left;
  let j = mid + 1;
  while (i <= mid && j <= right) {
    const takeLeft = state.events[i].time < state.events[j].time ||
      (state.events[i].time === state.events[j].time && state.events[i].id <= state.events[j].id);
    buf.push(takeLeft ? state.events[i++] : state.events[j++]);
  }
  while (i <= mid) buf.push(state.events[i++]);
  while (j <= right) buf.push(state.events[j++]);
  for (let k = 0; k < buf.length; k++) state.events[left + k] = buf[k];
}

function mergeSortRec(left: number, right: number): void {
  if (left >= right) return;
  const mid = left + Math.floor((right - left) / 2);
  mergeSortRec(left, mid);
  mergeSortRec(mid + 1, right);
  mergeRange(left, mid, right);
}

export function mergeSortEvents(): void {
  if (state.events.length > 1) mergeSortRec(0, state.events.length - 1);
}

export function lowerBoundTime(minute: number): number {
  let lo = 0;
  let hi = state.events.length;
  while (lo < hi) {
    const mid = lo + Math.floor((hi - lo) / 2);
    if (state.events[mid].time < minute) lo = mid + 1;
    else hi = mid;
  }
  return lo; // first index with time >= minute
}

export function upperBoundTime(minute: number): number {
  let lo = 0;
  let hi = state.events.length;
  while (lo < hi) {
    const mid = lo + Math.floor((hi - lo) / 2);
    if (state.events[mid].time <= minute) lo = mid + 1;
    else hi = mid;
  }
  return lo; // first index with time > minute
}

export function linearSearchEventById(id: number): number {
  for (let i = 0; i < state.events.length; i++) if (state.events[i].id === id) return i;
  return -1;
}

// ================================= tries ==================================

function trieCharIndex(c: string): number {
  if (c >= "0" && c <= "9") return c.charCodeAt(0) - 48;
  if (c === ".") return 10;
  if (c === ":") return 11;
  return -1;
}

function trieCharFromIndex(i: number): string {
  if (i >= 0 && i <= 9) return String.fromCharCode(48 + i);
  if (i === 10) return ".";
  return ":";
}

function newTrieNode(): TrieNode {
  return { child: new Array<TrieNode | null>(TRIE_ALPHA).fill(null), isEnd: false };
}

function trieHasChildren(n: TrieNode): boolean {
  return n.child.some((c) => c !== null);
}

export function trieClear(_root: TrieNode | null): null {
  // Nodes are garbage-collected in JS, so clearing is just dropping the root;
  // the function keeps the C++ API shape (trieClear returns the new root).
  return null;
}

export function trieInsert(root: TrieNode | null, key: string): { root: TrieNode; added: boolean } {
  const r = root ?? newTrieNode();
  let p = r;
  for (let i = 0; i < key.length; i++) {
    const idx = trieCharIndex(key[i]);
    if (idx < 0) return { root: r, added: false };
    if (!p.child[idx]) p.child[idx] = newTrieNode();
    p = p.child[idx] as TrieNode;
  }
  const added = !p.isEnd;
  p.isEnd = true;
  return { root: r, added };
}

// True when any stored key is a prefix of key (e.g. "198.51.100." matches an IP).
export function trieContainsPrefix(root: TrieNode | null, key: string): boolean {
  if (!root || !key) return false;
  let p = root;
  for (let i = 0; i < key.length; i++) {
    const idx = trieCharIndex(key[i]);
    if (idx < 0 || !p.child[idx]) return false;
    p = p.child[idx] as TrieNode;
    if (p.isEnd) return true;
  }
  return false;
}

function collectTrieKeys(n: TrieNode | null, current: string, out: string[], maxOut: number): void {
  if (!n || out.length >= maxOut) return;
  if (n.isEnd) out.push(current);
  for (let i = 0; i < TRIE_ALPHA && out.length < maxOut; i++) {
    if (!n.child[i]) continue;
    collectTrieKeys(n.child[i], current + trieCharFromIndex(i), out, maxOut);
  }
}

export function triePrefixSearch(root: TrieNode | null, prefix: string, maxOut: number): string[] {
  if (!root || maxOut <= 0) return [];
  let p: TrieNode = root;
  for (let i = 0; i < prefix.length; i++) {
    const idx = trieCharIndex(prefix[i]);
    if (idx < 0 || !p.child[idx]) return [];
    p = p.child[idx] as TrieNode;
  }
  const out: string[] = [];
  collectTrieKeys(p, prefix, out, maxOut);
  return out;
}

function removeTrieNode(node: TrieNode | null, key: string, pos: number, flag: { removed: boolean }): TrieNode | null {
  if (!node) return null;
  if (pos === key.length) {
    if (node.isEnd) { node.isEnd = false; flag.removed = true; }
  } else {
    const idx = trieCharIndex(key[pos]);
    if (idx >= 0 && node.child[idx]) node.child[idx] = removeTrieNode(node.child[idx], key, pos + 1, flag);
  }
  if (!node.isEnd && !trieHasChildren(node)) return null;
  return node;
}

export function trieRemove(root: TrieNode | null, key: string): { root: TrieNode | null; removed: boolean } {
  const flag = { removed: false };
  const newRoot = removeTrieNode(root, key, 0, flag);
  return { root: newRoot, removed: flag.removed };
}

function countTrieNodes(n: TrieNode | null): number {
  if (!n) return 0;
  let total = 1;
  for (const c of n.child) total += countTrieNodes(c);
  return total;
}

function countTrieKeys(n: TrieNode | null): number {
  if (!n) return 0;
  let total = n.isEnd ? 1 : 0;
  for (const c of n.child) total += countTrieKeys(c);
  return total;
}

export function trieNodeCount(root: TrieNode | null): number {
  return countTrieNodes(root);
}

export function trieKeyCount(root: TrieNode | null): number {
  return countTrieKeys(root);
}

// ======================= alert priority queue (min-heap) ==================

function alertComesFirst(a: number, b: number): boolean {
  const A = state.alerts[a];
  const B = state.alerts[b];
  if (A.severity !== B.severity) return A.severity > B.severity;
  if (A.time !== B.time) return A.time < B.time;
  return A.id < B.id;
}

export function alertHeapClear(): void {
  state.alertHeap = [];
}

export function alertHeapSize(): number {
  return state.alertHeap.length;
}

export function alertHeapPeek(): number {
  return state.alertHeap.length > 0 ? state.alertHeap[0] : -1;
}

export function alertHeapPush(alertIndex: number): void {
  if (alertIndex < 0 || alertIndex >= state.alerts.length) return;
  if (state.alertHeap.length >= MAX_ALERTS) return;
  const heap = state.alertHeap;
  let i = heap.length;
  heap.push(alertIndex);
  while (i > 0) {
    const p = Math.floor((i - 1) / 2);
    if (!alertComesFirst(heap[i], heap[p])) break;
    [heap[i], heap[p]] = [heap[p], heap[i]];
    i = p;
  }
}

export function alertHeapPop(): number {
  const heap = state.alertHeap;
  if (heap.length === 0) return -1;
  const top = heap[0];
  const last = heap.pop() as number;
  if (heap.length > 0) {
    heap[0] = last;
    let i = 0;
    while (true) {
      const left = 2 * i + 1;
      const right = 2 * i + 2;
      let best = i;
      if (left < heap.length && alertComesFirst(heap[left], heap[best])) best = left;
      if (right < heap.length && alertComesFirst(heap[right], heap[best])) best = right;
      if (best === i) break;
      [heap[i], heap[best]] = [heap[best], heap[i]];
      i = best;
    }
  }
  return top;
}

export function rebuildAlertHeap(): void {
  alertHeapClear();
  for (let i = 0; i < state.alerts.length; i++) if (state.alerts[i].status === ALERT_OPEN) alertHeapPush(i);
}

// ======================== rank max heap (RankItem) ========================

function rankComesFirst(a: RankItem, b: RankItem): boolean {
  if (a.score !== b.score) return a.score > b.score;
  return a.name < b.name;
}

function rankSiftDown(heap: RankItem[], n: number, i: number): void {
  while (true) {
    const left = 2 * i + 1;
    const right = 2 * i + 2;
    let best = i;
    if (left < n && rankComesFirst(heap[left], heap[best])) best = left;
    if (right < n && rankComesFirst(heap[right], heap[best])) best = right;
    if (best === i) break;
    [heap[i], heap[best]] = [heap[best], heap[i]];
    i = best;
  }
}

export function maxHeapBuildRank(heap: RankItem[], n: number): void {
  for (let i = Math.floor(n / 2) - 1; i >= 0; i--) rankSiftDown(heap, n, i);
}

export function maxHeapPopRank(heap: RankItem[], n: { value: number }): RankItem {
  const top: RankItem = { name: "", score: 0 };
  if (n.value <= 0) return top;
  Object.assign(top, heap[0]);
  heap[0] = heap[--n.value];
  if (n.value > 0) rankSiftDown(heap, n.value, 0);
  return top;
}

// ===================== quick sort + insertion sort ========================

function quickSortRec(arr: RankItem[], low: number, high: number): void {
  if (low >= high) return;
  const pivot = arr[high];
  let i = low - 1;
  for (let j = low; j < high; j++) {
    if (rankComesFirst(arr[j], pivot)) {
      i++;
      [arr[i], arr[j]] = [arr[j], arr[i]];
    }
  }
  [arr[i + 1], arr[high]] = [arr[high], arr[i + 1]];
  quickSortRec(arr, low, i);
  quickSortRec(arr, i + 2, high);
}

export function quickSortRanks(arr: RankItem[], low: number, high: number): void {
  quickSortRec(arr, low, high);
}

export function insertionSortAlertIndices(idx: number[], n: number): void {
  for (let i = 1; i < n; i++) {
    const key = idx[i];
    let j = i - 1;
    while (j >= 0 && alertComesFirst(key, idx[j])) { idx[j + 1] = idx[j]; j--; }
    idx[j + 1] = key;
  }
}

// ======================== analyst circular queue ==========================

export function analystRingInit(): void {
  state.analystFront = 0;
  state.analystRear = 0;
  state.analystRingCount = 0;
  state.analystRing = [];
  for (let i = 0; i < MAX_ANALYSTS; i++) {
    state.analystRing[state.analystRear] = i;
    state.analystRear = (state.analystRear + 1) % MAX_ANALYSTS;
    state.analystRingCount++;
  }
}

export function analystRingSize(): number {
  return state.analystRingCount;
}

// Dequeue the next analyst, then enqueue the same analyst at the rear.
export function analystRingNext(): number {
  if (state.analystRingCount === 0) return -1;
  const value = state.analystRing[state.analystFront];
  state.analystFront = (state.analystFront + 1) % MAX_ANALYSTS;
  state.analystRingCount--;
  state.analystRing[state.analystRear] = value;
  state.analystRear = (state.analystRear + 1) % MAX_ANALYSTS;
  state.analystRingCount++;
  return value;
}

// =========================== history stack ================================

export function historyPush(action: string, alertId: number, oldStatus: number, newStatus: number,
  oldAnalyst: number, newAnalyst: number, oldResolvedTime: number, newResolvedTime: number, time: number): void {
  state.historyTop = {
    action, alertId, oldStatus, newStatus, oldAnalyst, newAnalyst,
    oldResolvedTime, newResolvedTime, time, next: state.historyTop,
  };
  state.historyCount++;
}

export function historyPop(): HistoryNode | null {
  if (!state.historyTop) return null;
  const node = state.historyTop;
  state.historyTop = node.next;
  state.historyCount--;
  return { ...node, next: null };
}

export function historyClear(): void {
  state.historyTop = null;
  state.historyCount = 0;
}

// ============================ event generator =============================

export function eventTypeName(type: number): string {
  switch (type) {
    case EV_LOGIN_FAIL: return "login_failed";
    case EV_LOGIN_SUCCESS: return "login_success";
    case EV_CONNECTION: return "connection";
    case EV_SERVICE_ACCESS: return "service_access";
    case EV_FILE_ACCESS: return "file_access";
  }
  return "unknown";
}

export function severityName(severity: number): string {
  switch (severity) {
    case SEV_LOW: return "Low";
    case SEV_MEDIUM: return "Medium";
    case SEV_HIGH: return "High";
    case SEV_CRITICAL: return "Critical";
  }
  return "Unknown";
}

export function resetEvents(): void {
  state.events = [];
}

function addEvent(srcIp: string, dstIp: string, srcDevice: string, dstDevice: string,
  time: number, type: number, service: string, severity: number): boolean {
  if (state.events.length >= MAX_EVENTS) return false;
  state.events.push({
    id: state.events.length + 1, srcIp, dstIp, srcDevice, dstDevice,
    time, type, service, severity,
  });
  return true;
}

const BENIGN_EXT = ["203.0.113.10", "203.0.113.27", "203.0.113.41", "192.0.2.45", "192.0.2.88", "192.0.2.120"];

export function generateEvents(count: number): number {
  count = Math.max(100, Math.min(MAX_EVENTS, count));
  resetEvents();
  queueClear();
  hashClear();
  avlClear();
  state.ipTrie = trieClear(state.ipTrie);
  resetAlertSystem();
  resetRng();

  const burst = Math.floor((40 * count) / 1200);
  const flood = Math.floor((50 * count) / 1200);
  const restricted = Math.floor((12 * count) / 1200);
  const black = Math.floor((8 * count) / 1200);
  let unusual = count - burst - flood - restricted - black - Math.floor((count * 1080) / 1200);
  if (unusual < 0) unusual = 0;
  const baseline = count - burst - flood - restricted - black - unusual;

  // ---- baseline traffic ----
  for (let i = 0; i < baseline; i++) {
    const roll = randIn(0, 99);
    let type: number;
    if (roll < 35) type = EV_CONNECTION;
    else if (roll < 55) type = EV_LOGIN_SUCCESS;
    else if (roll < 70) type = EV_FILE_ACCESS;
    else if (roll < 85) type = EV_LOGIN_FAIL;
    else type = EV_SERVICE_ACCESS;

    let severity = SEV_LOW;
    if (type === EV_LOGIN_FAIL || type === EV_SERVICE_ACCESS) severity = SEV_MEDIUM;

    let service = "";
    if (type === EV_SERVICE_ACCESS) service = ["http", "https", "dns", "smtp"][randIn(0, 3)];
    else if (type === EV_FILE_ACCESS) service = "smb";

    const dstSeed = DEVICE_SEEDS[SERVERS[randIn(0, SERVERS.length - 1)]];
    let srcIp: string;
    let srcDev: string;
    if (randIn(0, 99) < 70) {
      const srcSeed = DEVICE_SEEDS[WORKSTATIONS[randIn(0, WORKSTATIONS.length - 1)]];
      srcIp = srcSeed.ip;
      srcDev = srcSeed.id;
    } else {
      srcIp = BENIGN_EXT[randIn(0, BENIGN_EXT.length - 1)];
      srcDev = "external";
    }
    addEvent(srcIp, dstSeed.ip, srcDev, dstSeed.id, randIn(0, MINUTES_PER_WEEK - 1), type, service, severity);
  }

  // ---- pattern 1: failed-login burst from the blacklisted IP ----
  const burstStart = MINUTES_PER_DAY + 120; // Day 2, 02:00
  for (let i = 0; i < burst; i++)
    addEvent("203.0.113.66", "10.0.2.10", "external", "web-server", burstStart + randIn(0, 14), EV_LOGIN_FAIL, "", SEV_MEDIUM);

  // ---- pattern 2: connection flood ----
  const floodStart = 3 * MINUTES_PER_DAY + 840; // Day 4, 14:00
  for (let i = 0; i < flood; i++)
    addEvent("198.51.100.23", "10.0.2.10", "external", "web-server", floodStart + randIn(0, 9), EV_CONNECTION, "", SEV_LOW);

  // ---- pattern 3: restricted-service attempts ----
  const resStart = 4 * MINUTES_PER_DAY + 180; // Day 5, 03:00
  const restrictedSvc = ["telnet", "rdp", "sql"];
  for (let i = 0; i < restricted; i++)
    addEvent("192.0.2.77", "10.0.2.20", "external", "db-server", resStart + randIn(0, 29), EV_SERVICE_ACCESS, restrictedSvc[i % 3], SEV_HIGH);

  // ---- pattern 4: scattered blacklisted-IP activity ----
  const blackDays = [2, 3, 5, 6];
  const blackType = [EV_LOGIN_FAIL, EV_SERVICE_ACCESS, EV_CONNECTION, EV_LOGIN_FAIL];
  for (let i = 0; i < black; i++) {
    const day = blackDays[i % 4];
    let t = day * MINUTES_PER_DAY + randIn(360, 1320);
    if (t >= MINUTES_PER_WEEK) t = MINUTES_PER_WEEK - 1;
    const svc = blackType[i % 4] === EV_SERVICE_ACCESS ? "rdp" : "";
    addEvent("203.0.113.66", "10.0.2.10", "external", "web-server", t, blackType[i % 4], svc, SEV_MEDIUM);
  }

  // ---- pattern 5: unusual internal communication ----
  const unusualStart = 5 * MINUTES_PER_DAY + 660; // Day 6, 11:00
  for (let i = 0; i < unusual; i++)
    addEvent("10.0.1.13", "10.0.2.20", "ws-03", "db-server", unusualStart + randIn(0, 19), EV_SERVICE_ACCESS, "sql", SEV_MEDIUM);

  mergeSortEvents();
  enqueueAllEvents();
  return state.events.length;
}

export function enqueueAllEvents(): void {
  for (let i = 0; i < state.events.length; i++) enqueueEvent(i);
}

// Dequeue one event at a time and index it in the hash table (both IPs), the
// time AVL tree and the observed-IP trie. The queue is empty afterwards.
export function processEventQueue(): number {
  let processed = 0;
  let idx = dequeueEvent();
  while (idx !== -1) {
    if (idx < 0 || idx >= state.events.length) { idx = dequeueEvent(); continue; }
    const e = state.events[idx];
    hashInsertEvent(e.srcIp, idx);
    if (e.dstIp !== e.srcIp) hashInsertEvent(e.dstIp, idx);
    avlInsert(e.time, idx);
    state.ipTrie = trieInsert(state.ipTrie, e.srcIp).root;
    if (e.dstIp !== e.srcIp) state.ipTrie = trieInsert(state.ipTrie, e.dstIp).root;
    processed++;
    idx = dequeueEvent();
  }
  return processed;
}

// ============================== detection =================================
export function setRule(idx: number, name: string, desc: string, threshold: number, window: number, severity: number): void {
  state.rules[idx] = { id: idx + 1, name, description: desc, threshold, window, severity, enabled: true };
}

export function resetRules(): void {
  setRule(0, "R1 Suspicious IP indicator", "Source IP matches a suspicious IP or prefix in the indicator trie", 0, 0, SEV_HIGH);
  setRule(1, "R2 Repeated failed logins", "Failed logins from one source IP inside the window reach the threshold", 8, 10, SEV_HIGH);
  setRule(2, "R3 Connection flood", "Connection events from one source IP inside the window reach the threshold", 25, 10, SEV_CRITICAL);
  setRule(3, "R4 Restricted service access", "Service access to telnet, rdp or sql", 0, 0, SEV_HIGH);
  setRule(4, "R5 Unusual internal communication", "Workstation (not admin-pc) talks directly to db-server using sql", 0, 0, SEV_MEDIUM);
  setRule(5, "R6 High event frequency", "Events of any type from one source IP inside the window reach the threshold", 30, 30, SEV_LOW);
}

export function resetAlertSystem(): void {
  state.alerts = [];
  state.suppressedAlertCount = 0;
  state.simNow = 0;
  alertHeapClear();
  historyClear();
  hashClearAlertCounts();
}

export function addSuspiciousIndicator(ind: string): number {
  if (!ind || state.suspiciousList.length >= MAX_INDICATORS) return -1;
  if (state.suspiciousList.includes(ind)) return -1;
  const res = trieInsert(state.suspiciousTrie, ind);
  if (!res.added) return -1;
  state.suspiciousTrie = res.root;
  state.suspiciousList.push(ind);
  return state.suspiciousList.length - 1;
}

export function removeSuspiciousIndicator(ind: string): boolean {
  const pos = state.suspiciousList.indexOf(ind);
  if (pos === -1) return false;
  const res = trieRemove(state.suspiciousTrie, ind);
  if (!res.removed) return false;
  state.suspiciousTrie = res.root;
  state.suspiciousList.splice(pos, 1);
  return true;
}

export function initDetection(): void {
  resetRules();
  state.duplicateInterval = 5;
  state.suspiciousList = [];
  state.suspiciousTrie = trieClear(state.suspiciousTrie);
  addSuspiciousIndicator("203.0.113.66");
  addSuspiciousIndicator("198.51.100.");
  addSuspiciousIndicator("192.0.2.77");
  analystRingInit();
  resetAlertSystem();
}

export function isSuspiciousSource(ip: string): boolean {
  return trieContainsPrefix(state.suspiciousTrie, ip);
}

export function isRestrictedService(service: string): boolean {
  return service === "telnet" || service === "rdp" || service === "sql";
}

function countRecentEvents(index: number, srcIp: string, typeFilter: number, window: number): number {
  const cutoff = state.events[index].time - window;
  let count = 0;
  for (let j = index; j >= 0; j--) {
    if (state.events[j].time < cutoff) break;
    if (state.events[j].srcIp !== srcIp) continue;
    if (typeFilter >= 0 && state.events[j].type !== typeFilter) continue;
    count++;
  }
  return count;
}

function createAlert(eventIndex: number, ruleIndex: number): number {
  if (ruleIndex < 0 || ruleIndex >= RULE_COUNT || !state.rules[ruleIndex].enabled) return -1;
  if (eventIndex < 0 || eventIndex >= state.events.length) return -1;
  if (state.alerts.length >= MAX_ALERTS) return -1;
  const e = state.events[eventIndex];

  // duplicate suppression: same rule + same source IP inside the interval
  for (let j = state.alerts.length - 1; j >= 0; j--) {
    if (state.alerts[j].ruleId !== state.rules[ruleIndex].id) continue;
    if (state.alerts[j].srcIp !== e.srcIp) continue;
    if (e.time - state.alerts[j].time <= state.duplicateInterval) {
      state.suppressedAlertCount++;
      return -1;
    }
  }

  const idx = state.alerts.length;
  state.alerts.push({
    id: idx + 1,
    eventId: e.id,
    eventIndex,
    srcIp: e.srcIp,
    ruleId: state.rules[ruleIndex].id,
    severity: state.rules[ruleIndex].severity,
    time: e.time,
    status: ALERT_OPEN,
    analyst: -1,
    raisedTime: state.simNow,
    resolvedTime: -1,
  });
  hashAddAlert(e.srcIp);
  alertHeapPush(idx);
  return idx;
}

export function runDetection(): number {
  resetAlertSystem();
  if (queueSize() > 0) processEventQueue();
  if (state.events.length === 0) return 0;

  for (let i = 0; i < state.events.length; i++) {
    const e = state.events[i];
    if (state.rules[0].enabled && isSuspiciousSource(e.srcIp)) createAlert(i, 0);

    if (state.rules[1].enabled && e.type === EV_LOGIN_FAIL) {
      if (countRecentEvents(i, e.srcIp, EV_LOGIN_FAIL, state.rules[1].window) >= state.rules[1].threshold) createAlert(i, 1);
    }
    if (state.rules[2].enabled && e.type === EV_CONNECTION) {
      if (countRecentEvents(i, e.srcIp, EV_CONNECTION, state.rules[2].window) >= state.rules[2].threshold) createAlert(i, 2);
    }
    if (state.rules[3].enabled && e.type === EV_SERVICE_ACCESS && isRestrictedService(e.service)) createAlert(i, 3);
    if (state.rules[4].enabled && e.srcDevice.startsWith("ws-") && e.dstDevice === "db-server" && e.service === "sql") createAlert(i, 4);
    if (state.rules[5].enabled) {
      if (countRecentEvents(i, e.srcIp, -1, state.rules[5].window) >= state.rules[5].threshold) createAlert(i, 5);
    }
  }
  return state.alerts.length;
}

// ============================ alert workflow ==============================

export function alertStatusName(status: number): string {
  switch (status) {
    case ALERT_OPEN: return "Open";
    case ALERT_INVESTIGATING: return "Investigating";
    case ALERT_RESOLVED: return "Resolved";
    case ALERT_FALSE_POSITIVE: return "False Positive";
  }
  return "Unknown";
}

export function alertIndexById(id: number): number {
  if (id < 1 || id > state.alerts.length) return -1;
  if (state.alerts[id - 1].id === id) return id - 1;
  return state.alerts.findIndex((a) => a.id === id);
}

export function processNextAlert(): number {
  while (alertHeapSize() > 0) {
    const idx = alertHeapPop();
    if (idx < 0 || idx >= state.alerts.length) continue;
    const a = state.alerts[idx];
    if (a.status !== ALERT_OPEN) continue; // skip stale heap entries
    const oldAnalyst = a.analyst;
    const analyst = analystRingNext();
    a.status = ALERT_INVESTIGATING;
    a.analyst = analyst;
    a.resolvedTime = -1;
    historyPush("Alert investigated", a.id, ALERT_OPEN, ALERT_INVESTIGATING, oldAnalyst, a.analyst, -1, -1, state.simNow);
    return idx;
  }
  return -1;
}

export function updateAlertStatus(alertIndex: number, newStatus: number): boolean {
  if (alertIndex < 0 || alertIndex >= state.alerts.length) return false;
  if (newStatus < ALERT_OPEN || newStatus > ALERT_FALSE_POSITIVE) return false;
  const a = state.alerts[alertIndex];
  if (a.status === newStatus) return false;

  const oldStatus = a.status;
  const oldAnalyst = a.analyst;
  const oldResolved = a.resolvedTime;
  let newAnalyst = a.analyst;
  let newResolved = a.resolvedTime;
  let action: string;

  if (newStatus === ALERT_OPEN) {
    newAnalyst = -1;
    newResolved = -1;
    action = "Alert reopened";
  } else if (newStatus === ALERT_INVESTIGATING) {
    if (newAnalyst < 0) newAnalyst = analystRingNext();
    newResolved = -1;
    action = "Alert set to Investigating";
  } else {
    state.simNow += 15; // simulated investigation effort
    newResolved = state.simNow;
    action = newStatus === ALERT_RESOLVED ? "Alert resolved" : "Alert marked false positive";
  }

  a.status = newStatus;
  a.analyst = newAnalyst;
  a.resolvedTime = newResolved;
  historyPush(action, a.id, oldStatus, newStatus, oldAnalyst, newAnalyst, oldResolved, newResolved, state.simNow);
  rebuildAlertHeap();
  return true;
}

export function undoLastAlertAction(): boolean {
  const h = historyPop();
  if (!h) return false;
  const idx = alertIndexById(h.alertId);
  if (idx < 0) return false;
  const a = state.alerts[idx];
  a.status = h.oldStatus;
  a.analyst = h.oldAnalyst;
  a.resolvedTime = h.oldResolvedTime;
  rebuildAlertHeap();
  return true;
}

// ============================== analytics =================================

export function collectEventsForIp(ip: string): number[] {
  const entry = hashFind(ip);
  if (!entry) return [];
  const out: number[] = [];
  for (let p = entry.events; p && out.length < MAX_EVENTS; p = p.next) out.push(p.eventIndex);
  out.reverse(); // stored newest first -> chronological
  return out;
}

export function collectSuspiciousTimeline(): number[] {
  const ordered = avlRange(0, MINUTES_PER_WEEK - 1);
  const out: number[] = [];
  for (const idx of ordered) {
    const e = state.events[idx];
    if (isSuspiciousSource(e.srcIp) || isRestrictedService(e.service)) out.push(idx);
  }
  return out;
}

export function topAlertIps(maxOut: number): RankItem[] {
  const heap: RankItem[] = [];
  for (const bucket of state.hashTable)
    for (let e = bucket; e; e = e.next)
      if (e.alertCount > 0 && heap.length < MAX_EVENTS) heap.push({ name: e.key, score: e.alertCount });
  maxHeapBuildRank(heap, heap.length);
  const n = { value: heap.length };
  const out: RankItem[] = [];
  while (n.value > 0 && out.length < maxOut) out.push(maxHeapPopRank(heap, n));
  return out;
}

export function rankDeviceVolumes(): RankItem[] {
  const out: RankItem[] = [];
  for (const d of state.devices) {
    let count = 0;
    for (const e of state.events) if (e.srcDevice === d.id || e.dstDevice === d.id) count++;
    out.push({ name: d.id, score: count });
  }
  if (out.length > 0) quickSortRanks(out, 0, out.length - 1);
  return out;
}

export function alertSeverityCounts(): number[] {
  const counts = [0, 0, 0, 0, 0];
  for (const a of state.alerts) if (a.severity >= 1 && a.severity <= 4) counts[a.severity]++;
  return counts;
}

export function alertRuleCounts(): number[] {
  const counts = new Array<number>(RULE_COUNT).fill(0);
  for (const a of state.alerts) if (a.ruleId >= 1 && a.ruleId <= RULE_COUNT) counts[a.ruleId - 1]++;
  return counts;
}

export function hourlyActivity(): number[] {
  const counts = new Array<number>(24).fill(0);
  for (const e of state.events) {
    const hour = Math.floor((e.time % MINUTES_PER_DAY) / 60);
    if (hour >= 0 && hour < 24) counts[hour]++;
  }
  return counts;
}

export function averageResolutionMinutes(): number {
  let total = 0;
  let n = 0;
  for (const a of state.alerts) {
    if ((a.status === ALERT_RESOLVED || a.status === ALERT_FALSE_POSITIVE) && a.resolvedTime >= 0) {
      total += a.resolvedTime - a.raisedTime;
      n++;
    }
  }
  return n === 0 ? -1 : Math.trunc(total / n);
}

export function sortedAlertsBySeverity(): number[] {
  const out = state.alerts.map((_, i) => i);
  if (out.length > 1) insertionSortAlertIndices(out, out.length);
  return out;
}

// =============================== reports ==================================

function twoDigit(n: number): string {
  return (n < 10 ? "0" : "") + n;
}

export function formatSimTime(minutes: number): string {
  const day = Math.floor(minutes / MINUTES_PER_DAY) + 1;
  const m = Math.max(0, minutes % MINUTES_PER_DAY);
  return `D${day} ${twoDigit(Math.floor(m / 60))}:${twoDigit(m % 60)}`;
}

function safeFileToken(s: string): string {
  let out = "";
  for (const c of s) out += /[0-9a-zA-Z._-]/.test(c) ? c : "_";
  return out || "unknown";
}

function analystName(idx: number): string {
  return idx < 0 || idx >= MAX_ANALYSTS ? "unassigned" : state.analysts[idx];
}

export function incidentReportFileName(ip: string): string {
  return `incident_${safeFileToken(ip)}.txt`;
}

export function buildIncidentReport(ip: string): string {
  const lines: string[] = [];
  const idx = collectEventsForIp(ip);
  const entry = hashFind(ip);
  const linkedAlerts = entry ? entry.alertCount : 0;
  lines.push("SENTINEL GRID - INCIDENT INVESTIGATION REPORT");
  lines.push("=============================================");
  lines.push(`Subject IP        : ${ip}`);
  lines.push(`Suspicious match  : ${isSuspiciousSource(ip) ? "yes (trie prefix/indicator)" : "no"}`);
  lines.push(`Indexed events    : ${idx.length}`);
  lines.push(`Alerts linked     : ${linkedAlerts}`);
  if (idx.length > 0) {
    lines.push(`First seen        : ${formatSimTime(state.events[idx[0]].time)}`);
    lines.push(`Last seen         : ${formatSimTime(state.events[idx[idx.length - 1]].time)}`);
  }
  lines.push("");
  lines.push("ALERTS LINKED TO THIS SOURCE IP");
  let alertLines = 0;
  for (const a of state.alerts) {
    if (a.srcIp !== ip) continue;
    const r = a.ruleId - 1;
    lines.push(`  #${a.id} | ${severityName(a.severity)} | ${r >= 0 && r < RULE_COUNT ? state.rules[r].name : "Unknown rule"}` +
      ` | status ${alertStatusName(a.status)} | analyst ${analystName(a.analyst)} | event ${a.eventId} at ${formatSimTime(a.time)}`);
    alertLines++;
  }
  if (alertLines === 0) lines.push("  none");
  lines.push("");
  lines.push("CHRONOLOGICAL EVENT HISTORY");
  for (const ei of idx) {
    const e = state.events[ei];
    let line = `  ${formatSimTime(e.time)} | id ${e.id} | ${eventTypeName(e.type)} | sev ${severityName(e.severity)}` +
      ` | ${e.srcIp} -> ${e.dstIp} | ${e.srcDevice} -> ${e.dstDevice}`;
    if (e.service) line += ` | ${e.service}`;
    lines.push(line);
  }
  if (idx.length === 0) lines.push("  no events recorded for this IP");
  lines.push("");
  lines.push("Generated from simulated data only. No real system was contacted.");
  return lines.join("\n") + "\n";
}

function severityAndRuleLines(): string[] {
  const lines: string[] = [];
  const sev = alertSeverityCounts();
  lines.push("Alerts by severity:");
  for (let s = 1; s <= 4; s++) lines.push(`  ${severityName(s)}: ${sev[s]}`);
  const rc = alertRuleCounts();
  lines.push("Alerts by rule:");
  for (let r = 0; r < RULE_COUNT; r++) lines.push(`  ${state.rules[r].name}: ${rc[r]}`);
  return lines;
}

export function dailyReportFileName(day: number): string {
  return `report_daily_D${day}.txt`;
}

export function buildDailyReport(day: number): string | null {
  if (day < 1 || day > 7) return null;
  const start = (day - 1) * MINUTES_PER_DAY;
  const end = start + MINUTES_PER_DAY - 1;
  const byType = new Array<number>(EVENT_TYPE_COUNT).fill(0);
  const bySev = [0, 0, 0, 0, 0];
  let evCount = 0;
  for (const e of state.events) {
    if (e.time < start || e.time > end) continue;
    evCount++;
    if (e.type >= 0 && e.type < EVENT_TYPE_COUNT) byType[e.type]++;
    if (e.severity >= 1 && e.severity <= 4) bySev[e.severity]++;
  }
  const dayAlerts = state.alerts.filter((a) => a.time >= start && a.time <= end).length;
  const lines: string[] = [];
  lines.push(`SENTINEL GRID - DAILY SECURITY REPORT - DAY ${day}`);
  lines.push("===============================================");
  lines.push(`Window: ${formatSimTime(start)} to ${formatSimTime(end)}`);
  lines.push(`Events: ${evCount}`);
  lines.push("Events by type:");
  for (let t = 0; t < EVENT_TYPE_COUNT; t++) lines.push(`  ${eventTypeName(t)}: ${byType[t]}`);
  lines.push("Events by severity:");
  for (let s = 1; s <= 4; s++) lines.push(`  ${severityName(s)}: ${bySev[s]}`);
  lines.push(`Alerts raised with event time on this day: ${dayAlerts}`);
  lines.push(...severityAndRuleLines());
  lines.push(`Duplicate alerts suppressed in the latest detection run: ${state.suppressedAlertCount}`);
  lines.push("");
  lines.push("Simulated data only.");
  return lines.join("\n") + "\n";
}

export const WEEKLY_REPORT_FILE = "report_weekly.txt";

export function buildWeeklyReport(): string {
  const lines: string[] = [];
  lines.push("SENTINEL GRID - WEEKLY SECURITY REPORT");
  lines.push("======================================");
  lines.push(`Devices: ${state.devices.length}, Events: ${state.events.length}, Alerts: ${state.alerts.length}`);
  lines.push(`Alerts suppressed as duplicates: ${state.suppressedAlertCount}`);
  lines.push(...severityAndRuleLines());
  const statusCount = [0, 0, 0, 0];
  for (const a of state.alerts) if (a.status >= 0 && a.status <= 3) statusCount[a.status]++;
  lines.push("Alerts by status:");
  for (let s = 0; s < 4; s++) lines.push(`  ${alertStatusName(s)}: ${statusCount[s]}`);
  const avg = averageResolutionMinutes();
  lines.push(`Average alert resolution time: ${avg < 0 ? "no closed alerts yet" : `${avg} simulated minutes`}`);
  lines.push("");
  lines.push("Top alert-generating IPs:");
  const top = topAlertIps(10);
  if (top.length === 0) lines.push("  none");
  top.forEach((t, i) => lines.push(`  ${i + 1}. ${t.name} - ${t.score} alerts`));
  lines.push("");
  lines.push("Device event volume:");
  for (const d of rankDeviceVolumes()) lines.push(`  ${d.name}: ${d.score} events`);
  const hourly = hourlyActivity();
  lines.push("");
  lines.push("Hourly activity (all 7 days, UTC-style hour 0-23):");
  for (let h = 0; h < 24; h++) lines.push(`  ${twoDigit(h)}:00 ${hourly[h]}`);
  lines.push("");
  lines.push("Simulated data only.");
  return lines.join("\n") + "\n";
}

// ============================= persistence ================================

export const SAVE_FILES = ["devices.txt", "edges.txt", "events.txt", "rules.txt", "blacklist.txt", "alerts.txt"] as const;

export function serializeState(): Record<string, string> {
  const files: Record<string, string> = {};
  // devices
  const dev: string[] = [String(state.devices.length)];
  for (const d of state.devices) dev.push(`${d.id} ${d.ip} ${d.type} ${d.online ? 1 : 0}`);
  files["devices.txt"] = dev.join("\n") + "\n";
  // edges (undirected, saved once)
  const edges: string[] = [];
  for (let i = 0; i < state.devices.length; i++)
    for (let n = state.devices[i].head; n; n = n.next)
      if (i < n.to) edges.push(`${i} ${n.to} ${n.latency} ${n.active ? 1 : 0}`);
  files["edges.txt"] = [String(edges.length), ...edges].join("\n") + "\n";
  // events
  const ev: string[] = [String(state.events.length)];
  for (const e of state.events)
    ev.push(`${e.id} ${e.srcIp} ${e.dstIp} ${e.srcDevice} ${e.dstDevice} ${e.time} ${e.type} ${e.service || "-"} ${e.severity}`);
  files["events.txt"] = ev.join("\n") + "\n";
  // rules
  const rules: string[] = [String(state.duplicateInterval)];
  for (const r of state.rules) rules.push(`${r.id} ${r.threshold} ${r.window} ${r.severity} ${r.enabled ? 1 : 0}`);
  files["rules.txt"] = rules.join("\n") + "\n";
  // indicators
  files["blacklist.txt"] = [String(state.suspiciousList.length), ...state.suspiciousList].join("\n") + "\n";
  // alerts
  const al: string[] = [`${state.alerts.length} ${state.suppressedAlertCount} ${state.simNow}`];
  for (const a of state.alerts)
    al.push(`${a.id} ${a.eventId} ${a.srcIp} ${a.ruleId} ${a.severity} ${a.time} ${a.status} ${a.analyst} ${a.raisedTime} ${a.resolvedTime}`);
  files["alerts.txt"] = al.join("\n") + "\n";
  return files;
}

export interface LoadResult {
  ok: boolean;
  message: string;
}

export function loadState(files: Record<string, string>): LoadResult {
  for (const name of SAVE_FILES) if (!(name in files)) {
    return { ok: false, message: "Missing save file(s). Save first (devices, edges, events, rules, blacklist, alerts)." };
  }
  const lines = (name: string) => (files[name] ?? "").split(/\r?\n/).filter((l) => l.trim() !== "");
  const tokens = (name: string) => lines(name).join(" ").split(/\s+/).filter(Boolean);

  // Devices
  const devTok = tokens("devices.txt");
  const dc = Number(devTok[0] ?? NaN);
  if (!Number.isInteger(dc) || dc < 0 || dc > MAX_DEVICES) return { ok: false, message: "devices.txt is malformed." };
  clearGraph();
  let p = 1;
  for (let i = 0; i < dc; i++) {
    const id = devTok[p++];
    const ip = devTok[p++];
    const type = Number(devTok[p++]);
    const online = Number(devTok[p++]);
    if (id === undefined || ip === undefined || (online !== 0 && online !== 1)) return { ok: false, message: "devices.txt is malformed." };
    const idx = addDevice(id, ip, type);
    if (idx === -1) return { ok: false, message: "devices.txt has a duplicate or invalid device." };
    if (!online) setDeviceOnline(idx, false);
  }

  // Links
  const edgeTok = tokens("edges.txt");
  const ec = Number(edgeTok[0] ?? NaN);
  if (!Number.isInteger(ec) || ec < 0 || ec > MAX_DEVICES * MAX_DEVICES) return { ok: false, message: "edges.txt is malformed." };
  p = 1;
  for (let i = 0; i < ec; i++) {
    const u = Number(edgeTok[p++]);
    const v = Number(edgeTok[p++]);
    const latency = Number(edgeTok[p++]);
    const active = Number(edgeTok[p++]);
    if (!Number.isInteger(u) || !Number.isInteger(v) || (active !== 0 && active !== 1)) return { ok: false, message: "edges.txt is malformed." };
    if (u < 0 || v < 0 || u >= state.devices.length || v >= state.devices.length || !addLinkByIndex(u, v, latency))
      return { ok: false, message: "edges.txt has an invalid or duplicate link." };
    if (!active) setLinkActive(state.devices[u].id, state.devices[v].id, false);
  }

  // Rules
  const ruleTok = tokens("rules.txt");
  const dup = Number(ruleTok[0] ?? NaN);
  if (!Number.isInteger(dup) || dup < 0 || dup > MINUTES_PER_DAY) return { ok: false, message: "rules.txt is malformed." };
  resetRules();
  state.duplicateInterval = dup;
  p = 1;
  for (let r = 0; r < RULE_COUNT; r++) {
    const id = Number(ruleTok[p++]);
    const threshold = Number(ruleTok[p++]);
    const window = Number(ruleTok[p++]);
    const severity = Number(ruleTok[p++]);
    const enabled = Number(ruleTok[p++]);
    if (id !== r + 1 || threshold < 0 || window < 0 || window > MINUTES_PER_WEEK ||
      severity < 1 || severity > 4 || (enabled !== 0 && enabled !== 1)) return { ok: false, message: "rules.txt is malformed." };
    state.rules[r].threshold = threshold;
    state.rules[r].window = window;
    state.rules[r].severity = severity;
    state.rules[r].enabled = enabled === 1;
  }

  // Indicators
  const indTok = tokens("blacklist.txt");
  const sc = Number(indTok[0] ?? NaN);
  if (!Number.isInteger(sc) || sc < 0 || sc > MAX_INDICATORS) return { ok: false, message: "blacklist.txt is malformed." };
  state.suspiciousList = [];
  state.suspiciousTrie = trieClear(state.suspiciousTrie);
  p = 1;
  for (let i = 0; i < sc; i++) {
    const ind = indTok[p++];
    if (!ind || addSuspiciousIndicator(ind) === -1) return { ok: false, message: "blacklist.txt has an invalid indicator." };
  }

  // Events
  const evTok = tokens("events.txt");
  const evCount = Number(evTok[0] ?? NaN);
  if (!Number.isInteger(evCount) || evCount < 0 || evCount > MAX_EVENTS) return { ok: false, message: "events.txt is malformed." };
  resetEvents();
  p = 1;
  for (let i = 0; i < evCount; i++) {
    const id = Number(evTok[p++]);
    const srcIp = evTok[p++];
    const dstIp = evTok[p++];
    const srcDevice = evTok[p++];
    const dstDevice = evTok[p++];
    const time = Number(evTok[p++]);
    const type = Number(evTok[p++]);
    let service = evTok[p++];
    const severity = Number(evTok[p++]);
    if (id === undefined || srcIp === undefined || dstIp === undefined || !Number.isInteger(time)) return { ok: false, message: "events.txt is malformed." };
    if (id <= 0 || time < 0 || time >= MINUTES_PER_WEEK || type < 0 || type >= EVENT_TYPE_COUNT || severity < 1 || severity > 4)
      return { ok: false, message: "events.txt has an invalid event field." };
    if (service === undefined) service = "-";
    state.events.push({
      id, srcIp, dstIp, srcDevice: srcDevice ?? "", dstDevice: dstDevice ?? "",
      time, type, service: service === "-" ? "" : service, severity,
    });
  }
  rebuildIndexesFromEvents();

  // Alerts
  resetAlertSystem();
  const alTok = tokens("alerts.txt");
  const ac = Number(alTok[0] ?? NaN);
  const savedSuppressed = Number(alTok[1] ?? NaN);
  const savedSimNow = Number(alTok[2] ?? NaN);
  if (!Number.isInteger(ac) || ac < 0 || ac > MAX_ALERTS || savedSuppressed < 0 || savedSimNow < 0)
    return { ok: false, message: "alerts.txt is malformed." };
  p = 3;
  for (let i = 0; i < ac; i++) {
    const id = Number(alTok[p++]);
    const eventId = Number(alTok[p++]);
    const srcIp = alTok[p++];
    const ruleId = Number(alTok[p++]);
    const severity = Number(alTok[p++]);
    const time = Number(alTok[p++]);
    const status = Number(alTok[p++]);
    const analyst = Number(alTok[p++]);
    const raised = Number(alTok[p++]);
    const resolved = Number(alTok[p++]);
    if (id <= 0 || ruleId < 1 || ruleId > RULE_COUNT || severity < 1 || severity > 4 ||
      time < 0 || time >= MINUTES_PER_WEEK || status < 0 || status > 3 ||
      analyst < -1 || analyst >= MAX_ANALYSTS || resolved < -1) return { ok: false, message: "alerts.txt has an invalid alert field." };
    state.alerts.push({
      id, eventId, eventIndex: linearSearchEventById(eventId), srcIp: srcIp ?? "",
      ruleId, severity, time, status, analyst, raisedTime: raised, resolvedTime: resolved,
    });
    hashAddAlert(srcIp ?? "");
  }
  state.suppressedAlertCount = savedSuppressed;
  state.simNow = savedSimNow;
  historyClear();
  rebuildAlertHeap();
  analystRingInit();

  return {
    ok: true,
    message: `Loaded saved state from text files (${state.devices.length} devices, ${state.events.length} events, ${state.alerts.length} alerts).`,
  };
}

export function rebuildIndexesFromEvents(): void {
  queueClear();
  hashClear();
  avlClear();
  state.ipTrie = trieClear(state.ipTrie);
  for (let i = 0; i < state.events.length; i++) {
    const e = state.events[i];
    hashInsertEvent(e.srcIp, i);
    if (e.dstIp !== e.srcIp) hashInsertEvent(e.dstIp, i);
    avlInsert(e.time, i);
    state.ipTrie = trieInsert(state.ipTrie, e.srcIp).root;
    if (e.dstIp !== e.srcIp) state.ipTrie = trieInsert(state.ipTrie, e.dstIp).root;
  }
}

