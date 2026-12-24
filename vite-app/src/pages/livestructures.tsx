import { useState } from "react";
import {
  Activity,
  ArrowRightLeft,
  ChevronLeft,
  ChevronRight,
  GitBranch,
  Hash,
  Layers,
  List,
  Network,
  Settings,
  Share2,
  Undo2,
} from "lucide-react";
import type { ReactNode } from "react";
import * as core from "@/sim/core";
import { useSim } from "@/hooks/use-sim";
import { StepView } from "@/components/StepView";
import type { Step, TreeNodeSnap, TrieNodeSnap } from "@/lib/dryrun";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { Button } from "@/components/ui/button";
import { cn } from "@/lib/utils";
import { formatTime, statusBg } from "@/lib/labels";

interface LiveStructuresProps {
  openDryRun?: (scenarioId: string) => void;
}

const TIER_Y = [0.12, 0.3, 0.55, 0.82];
const TRIE_ALPHA = "0123456789.:";
const EVENT_PAGE = 8;
const MAX_QUEUE_CHIPS = 18;

const SHORT_DEVICE: Record<string, string> = {
  "core-router": "RTR",
  "edge-switch-1": "SW1",
  "edge-switch-2": "SW2",
  "web-server": "WEB",
  "db-server": "DB",
  "file-server": "FILE",
  "mail-server": "MAIL",
  "admin-pc": "ADM",
  "dns-server": "DNS",
  "backup-server": "BAK",
};

const shortDevice = (id: string) => SHORT_DEVICE[id] ?? (id.startsWith("ws-") ? `W${id.slice(3)}` : id.slice(0, 6));

const countPointers = (head: core.EventPtr | null): number => {
  let n = 0;
  for (let p = head; p; p = p.next) n++;
  return n;
};

const liveStep = (partial: Omit<Step, "title" | "detail">): Step => ({ title: "", detail: "", ...partial });

function trieSnapshot(root: core.TrieNode | null): TrieNodeSnap[] {
  if (!root) return [];
  const out: TrieNodeSnap[] = [];
  const walk = (node: core.TrieNode, id: string, label: string, depth: number, parent?: string) => {
    out.push({ id, label, depth, parent, terminal: node.isEnd });
    node.child.forEach((child, ci) => {
      if (child) walk(child, `${id}.${ci}`, TRIE_ALPHA[ci] ?? "?", depth + 1, id);
    });
  };
  walk(root, "root", "root", 0);
  return out;
}

function StructureCard({
  id,
  title,
  icon,
  stats,
  concept,
  scenario,
  scenarioLabel,
  openDryRun,
  children,
  className,
}: {
  id: string;
  title: string;
  icon: ReactNode;
  stats: string;
  concept: string;
  scenario?: string;
  scenarioLabel?: string;
  openDryRun?: (scenarioId: string) => void;
  children: ReactNode;
  className?: string;
}) {
  return (
    <Card id={id} className={cn("scroll-mt-4 min-w-0", className)}>
      <CardHeader className="flex flex-wrap items-start justify-between gap-2">
        <div className="min-w-0">
          <CardTitle className="flex items-center gap-2 text-base">
            {icon} {title}
          </CardTitle>
          <p className="mt-1 max-w-2xl text-xs text-muted-foreground">{concept}</p>
        </div>
        <div className="flex flex-wrap items-center gap-2">
          <span className="font-mono text-[10px] text-muted-foreground">{stats}</span>
          {scenario && openDryRun && (
            <Button
              variant="outline"
              size="sm"
              className="h-7 px-2 font-mono text-[10px]"
              title={`Open the ${scenarioLabel ?? scenario} dry run`}
              onClick={() => openDryRun(scenario)}
            >
              Dry run: {scenarioLabel ?? scenario} →
            </Button>
          )}
        </div>
      </CardHeader>
      <CardContent className="space-y-3">{children}</CardContent>
    </Card>
  );
}

export function LiveStructuresPage({ openDryRun }: LiveStructuresProps) {
  useSim();
  const s = core.state;

  // ---- local UI state ----
  const [eventStart, setEventStart] = useState(0);
  const [showAllBuckets, setShowAllBuckets] = useState(false);
  const [avlLevels, setAvlLevels] = useState(5);

  // ---- graph: adjacency list ----
  const positions = s.devices.map((d) => {
    const sameTier = s.devices.filter((x) => x.type === d.type);
    const rank = sameTier.indexOf(d);
    const x = 60 + (rank + 1) * (880 / (sameTier.length + 1));
    const y = (TIER_Y[d.type] ?? 0.5) * 600;
    return { x: x / 10, y: y / 10 };
  });
  const graphNodes = s.devices.map((d, i) => ({
    id: String(i),
    label: shortDevice(d.id),
    x: positions[i].x,
    y: positions[i].y,
  }));
  const graphEdges: Array<{ a: string; b: string; active?: boolean }> = [];
  s.devices.forEach((d, i) => {
    for (let n = d.head; n; n = n.next) {
      if (i < n.to) {
        const other = s.devices[n.to];
        graphEdges.push({ a: String(i), b: String(n.to), active: n.active && d.online && !!other?.online });
      }
    }
  });
  const onlineCount = s.devices.filter((d) => d.online).length;
  const graphStep = liveStep({ graph: { nodes: graphNodes, edges: graphEdges } });

  // ---- event array window ----
  const totalEvents = s.events.length;
  const maxEventStart = Math.max(0, totalEvents - EVENT_PAGE);
  const start = Math.min(Math.max(0, eventStart), maxEventStart);
  const eventSlice = s.events.slice(start, start + EVENT_PAGE);

  // ---- FIFO event queue ----
  const queueItems: string[] = [];
  let qNode: core.QueueNode | null = s.queueFront;
  while (qNode && queueItems.length < MAX_QUEUE_CHIPS) {
    const ev = s.events[qNode.eventIndex];
    queueItems.push(ev ? `#${ev.id}` : `idx ${qNode.eventIndex}`);
    qNode = qNode.next;
  }
  const qMore = s.queueCount - queueItems.length;
  if (qMore > 0) queueItems.push(`… +${qMore} more`);
  const queueStep = liveStep({ queue: { items: queueItems, front: 0 } });

  // ---- hash table ----
  const hashBuckets: Array<{ key: string; items: string[] }> = [];
  for (let b = 0; b < core.HASH_SIZE; b++) {
    let entry = s.hashTable[b];
    if (!entry && !showAllBuckets) continue;
    const items: string[] = [];
    for (; entry; entry = entry.next) {
      const n = countPointers(entry.events);
      items.push(`${entry.key} (${n} ev${entry.alertCount > 0 ? `, ${entry.alertCount} alerts` : ""})`);
    }
    hashBuckets.push({ key: String(b), items });
  }
  const hashStep = liveStep({ buckets: hashBuckets });

  // ---- AVL time index (top N levels) ----
  const avlNodes: TreeNodeSnap[] = [];
  let avlShown = 0;
  let avlOrder = 0;
  const walkAvl = (n: core.TimeNode | null, parent: string | undefined, depth: number) => {
    if (!n || depth >= avlLevels) return;
    const id = `n${n.time}`;
    walkAvl(n.left, id, depth + 1);
    avlNodes.push({
      id,
      label: String(n.time),
      parent,
      order: avlOrder++,
      depth,
      tip: `${formatTime(n.time)} · balance ${core.avlBalance(n)} · ${countPointers(n.events)} event(s)`,
    });
    avlShown++;
    walkAvl(n.right, id, depth + 1);
  };
  walkAvl(s.avlRoot, undefined, 0);
  const avlTotal = core.avlNodeCount();
  const avlTreeStep = liveStep({ tree: avlNodes, activeTree: s.avlRoot ? [`n${s.avlRoot.time}`] : [] });

  // ---- tries ----
  const observedTrieStep = liveStep({ trie: trieSnapshot(s.ipTrie), trieActive: [] });
  const suspiciousTrieStep = liveStep({ trie: trieSnapshot(s.suspiciousTrie), trieActive: [] });

  // ---- alert min-heap ----
  const heapItems = s.alertHeap.map((idx) => {
    const a = s.alerts[idx];
    return a ? `#${a.id}` : "?";
  });
  const heapNodes: TreeNodeSnap[] = [];
  let heapOrder = 0;
  const walkHeap = (i: number, parent: string | undefined, depth: number) => {
    if (i >= s.alertHeap.length) return;
    const id = `i${i}`;
    walkHeap(2 * i + 1, id, depth + 1);
    const a = s.alerts[s.alertHeap[i]];
    heapNodes.push({
      id,
      label: a ? `#${a.id}` : "?",
      parent,
      order: heapOrder++,
      depth,
      tip: a ? `#${a.id} · ${core.severityName(a.severity)} · ${s.rules[a.ruleId - 1]?.name ?? "rule"} · ${a.srcIp}` : undefined,
    });
    walkHeap(2 * i + 2, id, depth + 1);
  };
  walkHeap(0, undefined, 0);
  const heapStep = liveStep({
    array: { items: heapItems, marks: s.alertHeap.length ? { 0: "active" } : undefined },
    tree: heapNodes,
    activeTree: s.alertHeap.length ? ["i0"] : [],
  });
  const rootAlertIdx = core.alertHeapPeek();
  const rootAlert = rootAlertIdx >= 0 ? s.alerts[rootAlertIdx] : null;

  // ---- analyst circular queue ----
  const ringItems = Array.from({ length: core.MAX_ANALYSTS }, (_, i) => {
    const ai = s.analystRing[i];
    if (ai === undefined || ai === null) return "";
    const name = s.analysts[ai] ?? `#${ai}`;
    return `${ai + 1}:${name.split(" ")[0]}`;
  });
  const ringNextIdx = s.analystRingCount > 0 ? s.analystRing[s.analystFront] : -1;
  const ringStep = liveStep({
    queue: { items: ringItems, front: s.analystFront, capacity: core.MAX_ANALYSTS, circular: true },
  });

  // ---- undo history stack ----
  const historyItems: string[] = [];
  for (let h = s.historyTop; h && historyItems.length < 20; h = h.next) {
    historyItems.push(`#${h.alertId} ${h.action} · ${core.alertStatusName(h.oldStatus)} → ${core.alertStatusName(h.newStatus)}`);
  }
  historyItems.reverse();
  const historyStep = liveStep({ stack: historyItems });

  const sections = [
    { id: "live-graph", label: "Graph" },
    { id: "live-events", label: "Event array" },
    { id: "live-queue", label: "FIFO queue" },
    { id: "live-hash", label: "Hash table" },
    { id: "live-avl", label: "AVL tree" },
    { id: "live-tries", label: "Tries" },
    { id: "live-heap", label: "Alert heap" },
    { id: "live-ring", label: "Analyst ring" },
    { id: "live-stack", label: "History stack" },
    { id: "live-rules", label: "Rules" },
  ];

  return (
    <div className="flex flex-col gap-4">
      <Card>
        <CardContent className="flex flex-col gap-3 pt-4">
          <div className="flex flex-wrap items-center gap-2">
            <span className="text-sm font-semibold">Live data structures in memory</span>
            <span className="text-[11px] text-muted-foreground">
              Read directly from <span className="font-mono">core.state</span> — changes as you use the header buttons or any other tab.
            </span>
          </div>
          <div className="font-mono text-[11px] text-muted-foreground">
            {s.events.length} events · {s.devices.length} devices · {s.hashEntryCount} hash IPs · {core.avlNodeCount()} AVL nodes ·{" "}
            {core.trieKeyCount(s.ipTrie)} observed trie keys · {core.trieKeyCount(s.suspiciousTrie)} indicators ·{" "}
            {core.alertHeapSize()} open in heap · {s.alerts.length} alerts · queue {s.queueCount}
          </div>
          <div className="flex flex-wrap gap-1.5">
            {sections.map((sec) => (
              <button
                key={sec.id}
                onClick={() => document.getElementById(sec.id)?.scrollIntoView({ behavior: "smooth", block: "start" })}
                className="rounded-md border border-border px-2 py-1 font-mono text-[10px] text-muted-foreground transition-colors hover:border-neon/40 hover:bg-neon-dim hover:text-neon"
              >
                {sec.label}
              </button>
            ))}
          </div>
        </CardContent>
      </Card>

      {/* ------------------------------------------------ graph / adjacency list */}
      <StructureCard
        id="live-graph"
        title="Network graph · adjacency list"
        icon={<Network className="size-4 text-neon" />}
        stats={`${s.devices.length} devices · ${graphEdges.length} links · ${onlineCount} online`}
        concept="Each Device owns a linked list of AdjNode links (neighbour, latency, active). BFS, DFS, Dijkstra and Prim all walk these chains."
        scenario="graph-bfs"
        scenarioLabel="BFS"
        openDryRun={openDryRun}
      >
        <StepView step={graphStep} />
        <p className="text-[10px] text-muted-foreground">
          Active links (both devices online, link not cut) are highlighted. Full clickable graph and DFS / Dijkstra / Prim live in the Topology tab.
        </p>
        <details className="rounded-lg border border-border/60 bg-background/30 p-2" open>
          <summary className="cursor-pointer font-mono text-[10px] tracking-[0.14em] text-muted-foreground uppercase">
            Live adjacency chains (linked lists)
          </summary>
          <div className="mt-2 max-h-64 space-y-1 overflow-y-auto">
            {s.devices.map((d, i) => {
              const chain: Array<{ label: string; cut: boolean }> = [];
              for (let n = d.head; n; n = n.next) {
                const other = s.devices[n.to];
                chain.push({
                  label: `${other?.id ?? `#${n.to}`} · ${n.latency}ms ${n.active ? "UP" : "CUT"}`,
                  cut: !n.active || !other?.online,
                });
              }
              return (
                <div key={d.id} className="flex items-start gap-2 rounded-md border border-border/50 px-2 py-1">
                  <span className="mt-0.5 flex size-5 shrink-0 items-center justify-center rounded border border-border font-mono text-[9px] text-muted-foreground">
                    {i}
                  </span>
                  <span className="w-32 shrink-0 truncate font-mono text-[10px]" title={`${d.id} · ${d.ip} · ${d.online ? "online" : "OFFLINE"}`}>
                    {d.id}
                  </span>
                  <div className="flex flex-wrap gap-1">
                    {chain.length === 0 && <span className="font-mono text-[10px] text-muted-foreground/60">no links</span>}
                    {chain.map((it, j) => (
                      <span
                        key={j}
                        className={cn(
                          "rounded border px-1.5 py-0.5 font-mono text-[10px]",
                          it.cut ? "border-rose-500/40 bg-rose-500/10 text-rose-300" : "border-border bg-muted/40"
                        )}
                      >
                        {it.label}
                      </span>
                    ))}
                  </div>
                </div>
              );
            })}
          </div>
        </details>
      </StructureCard>

      {/* ------------------------------------------------ event array */}
      <StructureCard
        id="live-events"
        title="Event log array"
        icon={<List className="size-4 text-neon" />}
        stats={`${totalEvents} / ${core.MAX_EVENTS} slots · sorted by time, then ID`}
        concept="events[] is the append-only backing array scanned by detection, linear ID search and reports. Hash entries, AVL nodes and heap slots all store indices into it."
        scenario="merge-sort"
        scenarioLabel="Merge sort"
        openDryRun={openDryRun}
      >
        {totalEvents === 0 ? (
          <p className="rounded-md border border-dashed border-border py-6 text-center font-mono text-xs text-muted-foreground">
            events[] is empty — press Generate 1,200 in the header.
          </p>
        ) : (
          <>
            <div className="flex flex-wrap items-center gap-2">
              <Button variant="outline" size="sm" className="h-7 px-2" disabled={start <= 0}
                onClick={() => setEventStart(0)}>First</Button>
              <Button variant="outline" size="sm" className="h-7 px-2" disabled={start <= 0}
                onClick={() => setEventStart(Math.max(0, start - EVENT_PAGE))}>
                <ChevronLeft className="size-3.5" /> Prev
              </Button>
              <span className="font-mono text-[10px] text-muted-foreground tabular-nums">
                indices {start}–{Math.min(totalEvents, start + EVENT_PAGE) - 1} of {totalEvents}
              </span>
              <Button variant="outline" size="sm" className="h-7 px-2" disabled={start >= maxEventStart}
                onClick={() => setEventStart(Math.min(maxEventStart, start + EVENT_PAGE))}>
                Next <ChevronRight className="size-3.5" />
              </Button>
              <Button variant="outline" size="sm" className="h-7 px-2" disabled={start >= maxEventStart}
                onClick={() => setEventStart(maxEventStart)}>Latest</Button>
            </div>
            <div className="grid gap-1.5 sm:grid-cols-2 xl:grid-cols-4">
              {eventSlice.map((e, j) => (
                <div key={start + j} className="rounded-md border border-border/60 bg-muted/20 px-2 py-1.5 font-mono text-[10px]">
                  <div className="flex items-center justify-between text-muted-foreground">
                    <span>[{start + j}]</span>
                    <span>#{e.id}</span>
                  </div>
                  <div className="mt-0.5 truncate text-foreground">{core.eventTypeName(e.type)} · {core.severityName(e.severity)}</div>
                  <div className="truncate text-muted-foreground">{formatTime(e.time)} · {e.service || "—"}</div>
                  <div className="truncate text-sky-300" title={`${e.srcDevice} → ${e.dstDevice}`}>{e.srcIp} → {e.dstIp}</div>
                </div>
              ))}
            </div>
          </>
        )}
      </StructureCard>

      {/* ------------------------------------------------ FIFO queue */}
      <StructureCard
        id="live-queue"
        title="Event FIFO queue"
        icon={<ArrowRightLeft className="size-4 text-neon" />}
        stats={`${s.queueCount} waiting · front ${s.queueCount > 0 ? "ready" : "empty"}`}
        concept="Incoming events are enqueued at the rear and dequeued from the front. Processing drains the queue into the hash table, AVL tree and observed-IP trie."
        scenario="queue"
        scenarioLabel="Queue"
        openDryRun={openDryRun}
      >
        {s.queueCount === 0 ? (
          <p className="text-[11px] text-muted-foreground">
            Queue is empty (all events processed). Press <span className="font-mono">Generate 1,200</span> in the header to fill it, then{" "}
            <span className="font-mono">Process queue</span> to watch it drain.
          </p>
        ) : (
          <p className="text-[11px] text-muted-foreground">
            Linked queue of {s.queueCount} node(s) — showing {Math.min(s.queueCount, MAX_QUEUE_CHIPS)} from the front.
          </p>
        )}
        <StepView step={queueStep} />
      </StructureCard>

      {/* ------------------------------------------------ hash table */}
      <StructureCard
        id="live-hash"
        title="Hash table · IP index"
        icon={<Hash className="size-4 text-neon" />}
        stats={`${core.HASH_SIZE} buckets · ${s.hashEntryCount} IP entries · ${core.hashUsedBuckets()} used · longest chain ${core.hashMaxChainLength()}`}
        concept='hashTable[hash(ip)] holds a chained HashEntry per observed IP; each entry owns a linked list of event indices and an alert count. Entries read "IP (event count, alert count)".'
        scenario="hash-table"
        scenarioLabel="Hash table"
        openDryRun={openDryRun}
      >
        <label className="flex w-fit items-center gap-1.5 text-[11px] text-muted-foreground">
          <input
            type="checkbox"
            className="size-3.5 accent-sky-500"
            checked={showAllBuckets}
            onChange={(e) => setShowAllBuckets(e.target.checked)}
          />
          Show all {core.HASH_SIZE} buckets (including empty ones)
        </label>
        {hashBuckets.length === 0 ? (
          <p className="rounded-md border border-dashed border-border py-6 text-center font-mono text-xs text-muted-foreground">
            All buckets are empty — process the event queue.
          </p>
        ) : (
          <div className={cn(showAllBuckets && "max-h-96 overflow-y-auto pr-1")}>
            <StepView step={hashStep} />
          </div>
        )}
      </StructureCard>

      {/* ------------------------------------------------ AVL */}
      <StructureCard
        id="live-avl"
        title="AVL time index"
        icon={<GitBranch className="size-4 text-neon" />}
        stats={
          s.avlRoot
            ? `${avlTotal} nodes · height ${core.avlHeight(s.avlRoot)} · root ${formatTime(s.avlRoot.time)} · balance ${core.avlBalance(s.avlRoot)}`
            : "empty"
        }
        concept="One AVL node per distinct event minute; each node's events pointer list holds the event indices at that timestamp. Rotations keep height logarithmic for in-order timeline walks."
        scenario="avl"
        scenarioLabel="AVL tree"
        openDryRun={openDryRun}
      >
        {!s.avlRoot ? (
          <p className="rounded-md border border-dashed border-border py-6 text-center font-mono text-xs text-muted-foreground">
            AVL tree is empty — process the event queue.
          </p>
        ) : (
          <>
            <div className="flex flex-wrap items-center gap-2">
              <span className="text-[11px] text-muted-foreground">Show top levels:</span>
              {[3, 4, 5, 6].map((lv) => (
                <button
                  key={lv}
                  onClick={() => setAvlLevels(lv)}
                  className={cn(
                    "rounded border px-2 py-0.5 font-mono text-[10px] transition-colors",
                    avlLevels === lv
                      ? "border-neon/50 bg-neon-dim text-neon"
                      : "border-border text-muted-foreground hover:text-foreground"
                  )}
                >
                  {lv}
                </button>
              ))}
              <span className="font-mono text-[10px] text-muted-foreground">
                showing {avlShown} of {avlTotal} nodes ({avlLevels} of {core.avlHeight(s.avlRoot) + 1} levels)
              </span>
            </div>
            <div className="max-h-[420px] overflow-auto">
              <StepView step={avlTreeStep} />
            </div>
            <p className="text-[10px] text-muted-foreground">
              Node labels are simulated minutes since Day 1 00:00; hover a node for the formatted time, balance factor and event count. The root is highlighted.
            </p>
          </>
        )}
      </StructureCard>

      {/* ------------------------------------------------ tries */}
      <StructureCard
        id="live-tries"
        title="Tries · observed IPs and suspicious indicators"
        icon={<Layers className="size-4 text-neon" />}
        stats={`observed: ${core.trieKeyCount(s.ipTrie)} keys / ${core.trieNodeCount(s.ipTrie)} nodes · suspicious: ${core.trieKeyCount(s.suspiciousTrie)} keys / ${core.trieNodeCount(s.suspiciousTrie)} nodes`}
        concept="Each character of an IP address is an edge (digits, '.' and ':'). Green dots mark terminal keys. The observed trie indexes every seen src/dst IP for prefix search; the suspicious trie holds only the configured indicators."
        scenario="trie"
        scenarioLabel="Trie"
        openDryRun={openDryRun}
      >
        <div className="space-y-1.5">
          <div className="font-mono text-[10px] tracking-[0.14em] text-muted-foreground uppercase">
            Observed-IP trie (ipTrie) — all observed src/dst IPs
          </div>
          <div className="max-h-80 overflow-auto rounded-lg border border-border/50 bg-background/30 p-2">
            <StepView step={observedTrieStep} />
          </div>
        </div>
        <div className="space-y-1.5">
          <div className="flex flex-wrap items-center gap-2">
            <span className="font-mono text-[10px] tracking-[0.14em] text-muted-foreground uppercase">
              Suspicious-indicator trie (suspiciousTrie)
            </span>
            {s.suspiciousList.map((ind) => (
              <span key={ind} className="rounded border border-rose-500/40 bg-rose-500/10 px-1.5 py-0.5 font-mono text-[10px] text-rose-300">
                {ind}
              </span>
            ))}
          </div>
          <div className="max-h-72 overflow-auto rounded-lg border border-border/50 bg-background/30 p-2">
            <StepView step={suspiciousTrieStep} />
          </div>
        </div>
      </StructureCard>

      {/* ------------------------------------------------ alert heap + alerts array */}
      <StructureCard
        id="live-heap"
        title="Alert min-heap + alerts array"
        icon={<Activity className="size-4 text-neon" />}
        stats={`${s.alertHeap.length} open in heap · ${s.alerts.length} alert records · ${s.suppressedAlertCount} duplicates suppressed`}
        concept="alertHeap[] stores indices into alerts[]. The comparator orders highest severity first, then earliest time, then lowest id, so the root is always the next alert to process."
        scenario="min-heap"
        scenarioLabel="Min-heap"
        openDryRun={openDryRun}
      >
        <p className="text-[11px] text-muted-foreground">
          {rootAlert
            ? `Root (next to process): #${rootAlert.id} · ${core.severityName(rootAlert.severity)} · ${s.rules[rootAlert.ruleId - 1]?.name ?? "rule"} · ${rootAlert.srcIp} · ${formatTime(rootAlert.time)}`
            : "Heap is empty — no Open alerts in the priority queue."}
        </p>
        {s.alertHeap.length === 0 ? (
          <p className="rounded-md border border-dashed border-border py-6 text-center font-mono text-xs text-muted-foreground">
            Priority queue is empty — run detection or reopen/undo an alert.
          </p>
        ) : (
          <div className="max-h-[430px] overflow-auto">
            <StepView step={heapStep} />
          </div>
        )}
        <div className="space-y-1.5">
          <div className="font-mono text-[10px] tracking-[0.14em] text-muted-foreground uppercase">
            alerts[] backing array ({s.alerts.length} records)
          </div>
          {s.alerts.length === 0 ? (
            <span className="font-mono text-xs text-muted-foreground">empty</span>
          ) : (
            <div className="flex max-h-28 flex-wrap gap-1 overflow-y-auto">
              {s.alerts.map((a, i) => (
                <span
                  key={i}
                  title={`#${a.id} · ${core.severityName(a.severity)} · ${s.rules[a.ruleId - 1]?.name ?? "rule"} · ${a.srcIp} · ${core.alertStatusName(a.status)}`}
                  className={cn("rounded border px-1.5 py-0.5 font-mono text-[10px]", statusBg[a.status])}
                >
                  #{a.id}
                </span>
              ))}
            </div>
          )}
        </div>
      </StructureCard>

      <div className="grid gap-4 lg:grid-cols-2">
        {/* ------------------------------------------------ analyst ring */}
        <StructureCard
          id="live-ring"
          title="Analyst circular queue"
          icon={<Share2 className="size-4 text-neon" />}
          stats={`${s.analystRingCount} / ${core.MAX_ANALYSTS} in ring · front = ${ringNextIdx >= 0 ? s.analysts[ringNextIdx] : "—"}`}
          concept="A fixed 5-slot ring buffer rotates analysts: dequeue the front analyst, assign the alert, then enqueue that analyst at the rear."
          scenario="queue"
          scenarioLabel="Circular queue"
          openDryRun={openDryRun}
        >
          <StepView step={ringStep} />
          <p className="text-[10px] text-muted-foreground">
            Marked slot is the front (next assignment); Process Next Alert in the Alerts tab advances it.
          </p>
        </StructureCard>

        {/* ------------------------------------------------ history stack */}
        <StructureCard
          id="live-stack"
          title="Undo history stack"
          icon={<Undo2 className="size-4 text-neon" />}
          stats={`${s.historyCount} action${s.historyCount === 1 ? "" : "s"} on stack`}
          concept="Every status update pushes a linked HistoryNode onto the top. Undo pops the top and restores the previous status, analyst and resolved time."
          scenario="stack"
          scenarioLabel="Stack"
          openDryRun={openDryRun}
        >
          {s.historyCount === 0 && (
            <p className="text-[11px] text-muted-foreground">
              Stack is empty. Resolve, investigate or mark an alert False Positive in the Alerts tab, then come back to see the push — Undo Last pops it.
            </p>
          )}
          <StepView step={historyStep} />
        </StructureCard>
      </div>

      {/* ------------------------------------------------ rules array */}
      <StructureCard
        id="live-rules"
        title="Detection rules array"
        icon={<Settings className="size-4 text-neon" />}
        stats={`${s.rules.length} rules · duplicate window ${s.duplicateInterval} min`}
        concept="The six rule records detection scans against every event. Threshold and window are live-editable in the Detection tab; Run detection re-evaluates everything."
        openDryRun={openDryRun}
      >
        <div className="overflow-auto rounded-lg border border-border/60">
          <table className="w-full text-[11px]">
            <thead className="bg-card text-left text-muted-foreground">
              <tr>
                <th className="px-2 py-1.5">#</th>
                <th>Rule</th>
                <th>Threshold</th>
                <th>Window</th>
                <th>Severity</th>
                <th>Enabled</th>
              </tr>
            </thead>
            <tbody>
              {s.rules.map((r) => (
                <tr key={r.id} className="border-t border-border/40">
                  <td className="px-2 py-1 font-mono">R{r.id}</td>
                  <td className="px-2 py-1">{r.name}</td>
                  <td className="px-2 py-1 font-mono">{r.threshold === 0 ? "single event" : `≥ ${r.threshold} events`}</td>
                  <td className="px-2 py-1 font-mono">{r.window === 0 ? "—" : `${r.window} min`}</td>
                  <td className="px-2 py-1">{core.severityName(r.severity)}</td>
                  <td className="px-2 py-1 font-mono">{r.enabled ? "yes" : "no"}</td>
                </tr>
              ))}
              {s.rules.length === 0 && (
                <tr>
                  <td colSpan={6} className="px-3 py-4 text-center text-muted-foreground">No rules initialised.</td>
                </tr>
              )}
            </tbody>
          </table>
        </div>
        <p className="text-[10px] text-muted-foreground">
          Other live structures: analyst list ({s.analysts.length} names), RNG state ({s.rngState}), simulated clock ({s.simNow} min). Reports and rankings are computed on demand in Analytics / Investigation.
        </p>
      </StructureCard>
    </div>
  );
}
