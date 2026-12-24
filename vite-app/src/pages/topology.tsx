import { useEffect, useMemo, useRef, useState, type PointerEvent as ReactPointerEvent } from "react";
import { RotateCcw, ZoomIn, ZoomOut } from "lucide-react";
import * as core from "@/sim/core";
import { act } from "@/sim/store";
import { useSim } from "@/hooks/use-sim";
import { useToast } from "@/components/toast";
import { cn } from "@/lib/utils";
import { Badge } from "@/components/ui/badge";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { Dialog, DialogContent, DialogFooter, DialogHeader, DialogTitle } from "@/components/ui/dialog";
import { Input } from "@/components/ui/input";
import { Tabs, TabsContent, TabsList, TabsTrigger } from "@/components/ui/tabs";

const TYPE_NAMES = ["Router", "Switch", "Workstation", "Server"];
const TYPE_COLORS = ["#38bdf8", "#a78bfa", "#60a5fa", "#34d399"];
const TIER_Y = [0.12, 0.3, 0.55, 0.82];

interface Result {
  caption: string;
  lines: string[];
  nodes: Set<number>;
  edges: Set<string>;
}

const edgeKey = (a: number, b: number) => (a < b ? `${a}-${b}` : `${b}-${a}`);

const MIN_ZOOM = 0.5;
const MAX_ZOOM = 3;
const ZOOM_STEP = 0.25;

interface ZoomView {
  zoom: number;
  pan: { x: number; y: number };
}

const clampZoom = (z: number) => Math.min(MAX_ZOOM, Math.max(MIN_ZOOM, z));

const clampPan = (pan: { x: number; y: number }, zoom: number) => {
  const maxX = 500 * (zoom - 1);
  const maxY = 300 * (zoom - 1);
  return {
    x: Math.min(maxX, Math.max(-maxX, pan.x)),
    y: Math.min(maxY, Math.max(-maxY, pan.y)),
  };
};

export function TopologyPage() {
  useSim();
  const toast = useToast();
  const s = core.state;
  const [view, setView] = useState<ZoomView>({ zoom: 1, pan: { x: 0, y: 0 } });
  const viewRef = useRef(view);
  const svgRef = useRef<SVGSVGElement>(null);
  const dragRef = useRef<{ startX: number; startY: number; panX: number; panY: number } | null>(null);
  const didDragRef = useRef(false);
  const [dragging, setDragging] = useState(false);
  const [selected, setSelected] = useState(-1);
  const [algo, setAlgo] = useState(0);
  const [source, setSource] = useState(0);
  const [dest, setDest] = useState(1);
  const [result, setResult] = useState<Result | null>(null);
  const [addDeviceOpen, setAddDeviceOpen] = useState(false);
  const [addLinkOpen, setAddLinkOpen] = useState(false);
  const [newId, setNewId] = useState("");
  const [newIp, setNewIp] = useState("");
  const [newType, setNewType] = useState(2);
  const [linkA, setLinkA] = useState(0);
  const [linkB, setLinkB] = useState(1);
  const [latency, setLatency] = useState(2);

  // Layered deterministic layout: one row per device type, spread horizontally.
  const positions = useMemo(() => {
    return s.devices.map((d) => {
      const sameTier = s.devices.filter((x) => x.type === d.type);
      const rank = sameTier.indexOf(d);
      const x = 60 + (rank + 1) * (880 / (sameTier.length + 1));
      const y = (TIER_Y[d.type] ?? 0.5) * 600;
      return { x, y };
    });
  }, [s.devices]);

  // ---- map zoom / pan ----
  const applyView = (next: ZoomView) => {
    viewRef.current = next;
    setView(next);
  };

  // Zoom toward a viewBox point (defaults to the map centre). Pan is scaled
  // with the zoom so the point under the cursor/centre stays put; below 100%
  // the map centres itself again.
  const zoomAt = (targetZoom: number, qx = 500, qy = 300) => {
    const cur = viewRef.current;
    const nz = clampZoom(targetZoom);
    if (Math.abs(nz - cur.zoom) < 1e-4) return;
    if (nz <= 1) {
      applyView({ zoom: nz, pan: { x: 0, y: 0 } });
      return;
    }
    const k = nz / cur.zoom;
    const raw = {
      x: qx - 500 - k * (qx - 500 - cur.pan.x),
      y: qy - 300 - k * (qy - 300 - cur.pan.y),
    };
    applyView({ zoom: nz, pan: clampPan(raw, nz) });
  };

  const zoomBy = (delta: number) => zoomAt(viewRef.current.zoom + delta);
  const resetZoom = () => applyView({ zoom: 1, pan: { x: 0, y: 0 } });

  useEffect(() => {
    const svg = svgRef.current;
    if (!svg) return;
    const onWheel = (e: WheelEvent) => {
      e.preventDefault();
      const rect = svg.getBoundingClientRect();
      if (rect.width === 0 || rect.height === 0) return;
      const baseScale = Math.min(rect.width / 1000, rect.height / 600);
      const offsetX = (rect.width - 1000 * baseScale) / 2;
      const offsetY = (rect.height - 600 * baseScale) / 2;
      const qx = (e.clientX - rect.left - offsetX) / baseScale;
      const qy = (e.clientY - rect.top - offsetY) / baseScale;
      zoomAt(viewRef.current.zoom * (e.deltaY < 0 ? 1.15 : 1 / 1.15), qx, qy);
    };
    svg.addEventListener("wheel", onWheel, { passive: false });
    return () => svg.removeEventListener("wheel", onWheel);
  }, []);

  const onMapPointerDown = (e: ReactPointerEvent<SVGSVGElement>) => {
    didDragRef.current = false;
    if (viewRef.current.zoom <= 1 || e.button !== 0) return;
    dragRef.current = {
      startX: e.clientX,
      startY: e.clientY,
      panX: viewRef.current.pan.x,
      panY: viewRef.current.pan.y,
    };
    setDragging(true);
    e.currentTarget.setPointerCapture(e.pointerId);
  };

  const onMapPointerMove = (e: ReactPointerEvent<SVGSVGElement>) => {
    const d = dragRef.current;
    if (!d) return;
    const dxPx = e.clientX - d.startX;
    const dyPx = e.clientY - d.startY;
    if (Math.abs(dxPx) + Math.abs(dyPx) > 3) didDragRef.current = true;
    const rect = e.currentTarget.getBoundingClientRect();
    const baseScale = Math.min(rect.width / 1000, rect.height / 600) || 1;
    const z = viewRef.current.zoom;
    applyView({
      zoom: z,
      pan: clampPan({ x: d.panX + dxPx / baseScale, y: d.panY + dyPx / baseScale }, z),
    });
  };

  const onMapPointerEnd = (e: ReactPointerEvent<SVGSVGElement>) => {
    if (!dragRef.current) return;
    dragRef.current = null;
    setDragging(false);
    if (e.currentTarget.hasPointerCapture(e.pointerId)) e.currentTarget.releasePointerCapture(e.pointerId);
    // Let the click event that follows this pointerup see the drag flag, then
    // clear it so later normal clicks select devices again.
    window.setTimeout(() => { didDragRef.current = false; }, 0);
  };

  const runAlgorithm = () => {
    if (s.devices.length === 0) { toast("No devices in the topology."); return; }
    const src = Math.min(source, s.devices.length - 1);
    if (!s.devices[src]?.online) { toast(`${s.devices[src]?.id ?? "Device"} is offline.`); return; }
    const hops: number[] = new Array(core.MAX_DEVICES).fill(0);
    const parent: number[] = new Array(core.MAX_DEVICES).fill(-1);
    const order: number[] = new Array(core.MAX_DEVICES).fill(0);
    const nodes = new Set<number>();
    const edges = new Set<string>();
    const lines: string[] = [];
    let caption = "";

    if (algo === 0 || algo === 1) {
      const n = algo === 1 ? core.graphDfs(src, order, parent) : core.graphBfs(src, hops, parent, order);
      if (n === 0) { toast("Nothing reachable from the source."); return; }
      const seen = new Set<number>();
      for (let i = 0; i < n; i++) {
        const v = order[i];
        nodes.add(v);
        seen.add(v);
        if (parent[v] >= 0) edges.add(edgeKey(parent[v], v));
      }
      const seq = order.slice(0, n).map((v) => s.devices[v].id).join(" -> ");
      if (algo === 0) {
        lines.push(`BFS from ${s.devices[src].id} — visit order (queue, level by level):`, `  ${seq}`, "", "  Device            Hops");
        for (let i = 0; i < n; i++) lines.push(`  ${s.devices[order[i]].id.padEnd(16)} ${hops[order[i]]}`);
        caption = `BFS from ${s.devices[src].id} · ${n} device(s) reached`;
      } else {
        lines.push(`DFS from ${s.devices[src].id} — recursive preorder:`, `  ${seq}`);
        caption = `DFS from ${s.devices[src].id} · ${n} device(s) reached`;
      }
      const online = core.onlineDeviceCount();
      if (n < online) lines.push("", `${online - n} online device(s) not reachable from ${s.devices[src].id} (failed device or cut link).`);
    } else if (algo === 4) {
      // Enumerate all connected components among ONLINE devices (BFS from each unvisited node).
      const compOf = new Array<number>(s.devices.length).fill(-1);
      const comps: number[][] = [];
      for (let i = 0; i < s.devices.length; i++) {
        if (!s.devices[i].online || compOf[i] !== -1) continue;
        const h = new Array(core.MAX_DEVICES).fill(-1);
        const p = new Array(core.MAX_DEVICES).fill(-1);
        const o = new Array(core.MAX_DEVICES).fill(0);
        const n = core.graphBfs(i, h, p, o);
        const comp: number[] = [];
        for (let k = 0; k < n; k++) { comp.push(o[k]); compOf[o[k]] = comps.length; }
        comps.push(comp);
      }
      // Highlight the selected source's component (BFS tree rooted at source).
      const n = core.graphBfs(src, hops, parent, order);
      if (n === 0) { toast("Nothing reachable from the source."); return; }
      for (let i = 0; i < n; i++) {
        const v = order[i];
        nodes.add(v);
        if (parent[v] >= 0) edges.add(edgeKey(parent[v], v));
      }
      lines.push(`Connected components among online devices: ${comps.length}`);
      comps.forEach((c, idx) => {
        const marker = c.includes(src) ? "  ← contains selected source" : "";
        lines.push(`  C${idx + 1} [${c.length}]: ${c.map((v) => s.devices[v].id).join(", ")}${marker}`);
      });
      const offline = s.devices.filter((d) => !d.online).map((d) => d.id);
      if (offline.length) lines.push(`Offline (excluded): ${offline.join(", ")}`);
      caption = `Connected components · ${comps.length} component(s) · source in C${(compOf[src] ?? -1) + 1}`;
    } else if (algo === 2) {
      const dst = Math.min(dest, s.devices.length - 1);
      const dist: number[] = new Array(core.MAX_DEVICES).fill(-1);
      const n = core.graphDijkstra(src, dist, parent, order);
      if (n === 0) { toast("Source device is offline."); return; }
      for (let i = 0; i < n; i++) {
        const v = order[i];
        nodes.add(v);
        if (parent[v] >= 0) edges.add(edgeKey(parent[v], v));
      }
      lines.push(`Dijkstra from ${s.devices[src].id} — settled distances:`, "", "  Device            Latency");
      for (let i = 0; i < n; i++) {
        const v = order[i];
        lines.push(`  ${s.devices[v].id.padEnd(16)} ${dist[v] === -1 ? "-" : `${dist[v]} ms`}`);
      }
      lines.push("");
      if (dist[dst] === -1) {
        lines.push(`No active path from ${s.devices[src].id} to ${s.devices[dst].id}.`);
        caption = `Dijkstra from ${s.devices[src].id} · no path to ${s.devices[dst].id}`;
      } else {
        const path = core.buildPath(src, dst, parent);
        lines.push(`Shortest path (${dist[dst]} ms): ${path}`);
        nodes.clear(); edges.clear();
        let cur = dst;
        const pathNodes: number[] = [];
        while (cur >= 0 && cur < s.devices.length && pathNodes.length < core.MAX_DEVICES) {
          pathNodes.unshift(cur);
          if (cur === src) break;
          cur = parent[cur];
        }
        for (const v of pathNodes) nodes.add(v);
        for (let i = 1; i < pathNodes.length; i++) edges.add(edgeKey(pathNodes[i - 1], pathNodes[i]));
        caption = `Dijkstra · ${dist[dst]} ms · ${s.devices[src].id} -> ${s.devices[dst].id}`;
      }
    } else {
      const mstU: number[] = new Array(core.MAX_DEVICES).fill(0);
      const mstV: number[] = new Array(core.MAX_DEVICES).fill(0);
      const mstW: number[] = new Array(core.MAX_DEVICES).fill(0);
      const edgesCount = core.graphPrim(src, mstU, mstV, mstW);
      nodes.add(src);
      let total = 0;
      lines.push(`Prim minimum-latency spanning tree from ${s.devices[src].id}:`, "");
      for (let i = 0; i < edgesCount; i++) {
        lines.push(`  ${s.devices[mstU[i]].id.padEnd(15)} - ${s.devices[mstV[i]].id.padEnd(15)} ${mstW[i]} ms`);
        total += mstW[i];
        edges.add(edgeKey(mstU[i], mstV[i]));
        nodes.add(mstU[i]); nodes.add(mstV[i]);
      }
      const need = core.onlineDeviceCount() - 1;
      lines.push("");
      if (edgesCount < need) {
        lines.push(`Network is disconnected: tree covers ${edgesCount + 1} of ${core.onlineDeviceCount()} online devices. Total shown: ${total} ms`);
        caption = `Prim · disconnected · ${edgesCount + 1} of ${core.onlineDeviceCount()} online devices · ${total} ms`;
      } else {
        lines.push(`Total tree latency: ${total} ms (${edgesCount} links)`);
        caption = `Prim MST from ${s.devices[src].id} · ${edgesCount} links · ${total} ms`;
      }
    }
    setResult({ caption, lines, nodes, edges });
    toast(caption);
  };

  const addDevice = () => {
    const idx = act(() => core.addDevice(newId.trim(), newIp.trim(), newType));
    if (idx < 0) { toast("Could not add device (duplicate ID/IP, empty field, or table full)."); return; }
    setSelected(idx);
    setAddDeviceOpen(false);
    setNewId(""); setNewIp("");
    toast(`Added ${s.devices[idx].id} as ${TYPE_NAMES[newType]}.`);
  };

  const addNewLink = () => {
    if (!act(() => core.addLink(s.devices[linkA]?.id ?? "", s.devices[linkB]?.id ?? "", latency))) {
      toast("Could not add link (same device, duplicate link, or invalid latency).");
      return;
    }
    setAddLinkOpen(false);
    toast("Link added.");
  };

  const removeSelected = () => {
    if (selected < 0) { toast("Select a device first."); return; }
    const id = s.devices[selected].id;
    if (act(() => core.removeDevice(id))) { setSelected(-1); toast(`Device ${id} and its links removed.`); }
    else toast("Could not remove device.");
  };

  const toggleSelected = () => {
    if (selected < 0) { toast("Select a device first."); return; }
    act(() => core.setDeviceOnline(selected, !s.devices[selected].online));
    toast(`${s.devices[selected].id} is now ${s.devices[selected].online ? "OFFLINE" : "ONLINE"}.`);
  };

  const links = useMemo(() => {
    const out: Array<{ a: number; b: number; latency: number; active: boolean }> = [];
    for (let i = 0; i < s.devices.length; i++)
      for (let n = s.devices[i].head; n; n = n.next) if (i < n.to) out.push({ a: i, b: n.to, latency: n.latency, active: n.active });
    return out;
  }, [s.devices]);

  return (
    <div className="flex flex-col gap-4">
      <Card>
        <CardContent className="flex flex-wrap items-center gap-2 py-3">
          <Button variant="outline" size="sm" onClick={() => setAddDeviceOpen(true)}>+ Device</Button>
          <Button variant="outline" size="sm" onClick={removeSelected}>− Device</Button>
          <Button variant="outline" size="sm" onClick={() => setAddLinkOpen(true)} disabled={s.devices.length < 2}>+ Link</Button>
          <Button variant="outline" size="sm" onClick={toggleSelected}>Fail / Restore Device</Button>
          <Button variant="outline" size="sm" onClick={() => { act(() => core.initTopology()); setSelected(-1); setResult(null); toast("Default topology restored."); }}>Restore topology</Button>
          <span className="ml-auto flex flex-wrap items-center gap-3 text-[11px] text-muted-foreground">
            <span style={{ color: TYPE_COLORS[0] }}>● Router</span>
            <span style={{ color: TYPE_COLORS[1] }}>● Switch</span>
            <span style={{ color: TYPE_COLORS[2] }}>● Workstation</span>
            <span style={{ color: TYPE_COLORS[3] }}>● Server</span>
            <span className="text-muted-foreground">● Offline</span>
          </span>
        </CardContent>
      </Card>

      <div className="grid gap-4 xl:grid-cols-[1fr_380px]">
        <Card className="min-w-0">
          <CardHeader className="flex items-center justify-between">
            <CardTitle>Simulated topology · {s.devices.length} devices · {links.length} links</CardTitle>
            <Badge variant="outline">{selected >= 0 ? `Selected: ${s.devices[selected]?.id}` : "Click a device"}</Badge>
          </CardHeader>
          <CardContent>
            <div className="relative overflow-hidden rounded-xl border border-border/60 bg-[radial-gradient(circle_at_top_left,#0b1526,#060d1a)]">
              <svg
                ref={svgRef}
                viewBox="0 0 1000 600"
                className={cn(
                  "h-[560px] w-full touch-none select-none",
                  view.zoom > 1 && (dragging ? "cursor-grabbing" : "cursor-grab")
                )}
                onPointerDown={onMapPointerDown}
                onPointerMove={onMapPointerMove}
                onPointerUp={onMapPointerEnd}
                onPointerCancel={onMapPointerEnd}
              >
                <g
                  transform={`translate(${view.pan.x} ${view.pan.y}) translate(500 300) scale(${view.zoom}) translate(-500 -300)`}
                >
                  {links.map((l) => {
                    const a = positions[l.a];
                    const b = positions[l.b];
                    if (!a || !b) return null;
                    const highlighted = result?.edges.has(edgeKey(l.a, l.b));
                    const cut = !l.active;
                    return (
                      <line key={`${l.a}-${l.b}`} x1={a.x} y1={a.y} x2={b.x} y2={b.y}
                        stroke={highlighted ? "#7dd3fc" : cut ? "#f87171" : "#29416a"}
                        strokeWidth={highlighted ? 2.6 : 1.4}
                        strokeDasharray={cut ? "5 5" : undefined} />
                    );
                  })}
                  {s.devices.map((d, i) => {
                    const p = positions[i];
                    const color = TYPE_COLORS[d.type] ?? "#8596b0";
                    const hl = result?.nodes.has(i);
                    return (
                      <g key={d.id} transform={`translate(${p.x - 55}, ${p.y - 26})`} onClick={() => { if (!didDragRef.current) setSelected(i); }} className="cursor-pointer">
                        <rect width={110} height={52} rx={10}
                          fill={d.online ? "rgba(13,26,44,0.92)" : "#0f1726"}
                          stroke={selected === i ? "#22d3ee" : hl ? "#7dd3fc" : d.online ? color : "#37465e"}
                          strokeWidth={selected === i || hl ? 2.2 : 1.2}
                          strokeDasharray={d.online ? undefined : "4 4"} />
                        <rect x={8} y={8} width={4} height={36} rx={2} fill={d.online ? color : "#52627d"} />
                        <text x={20} y={22} fontSize={11} fontWeight={600} fill={d.online ? "#edf5ff" : "#7f8fa8"}>{d.id.length > 13 ? `${d.id.slice(0, 12)}…` : d.id}</text>
                        <text x={20} y={37} fontSize={9} fontFamily="monospace" fill={d.online ? "#8ba3c2" : "#f87171"}>{d.online ? d.ip : "OFFLINE"}</text>
                        <circle cx={98} cy={14} r={3.5} fill={d.online ? "#34d399" : "#f87171"} />
                      </g>
                    );
                  })}
                </g>
              </svg>
              <div className="absolute top-3 right-3 flex items-center gap-1 rounded-lg border border-border/60 bg-card/90 p-1 shadow-lg backdrop-blur">
                <Button type="button" variant="ghost" size="sm" className="h-7 w-7 p-0"
                  onClick={() => zoomBy(-ZOOM_STEP)} disabled={view.zoom <= MIN_ZOOM + 1e-4}
                  aria-label="Zoom out of topology" title="Zoom out">
                  <ZoomOut className="size-3.5" />
                </Button>
                <span className="min-w-11 text-center font-mono text-[10px] text-muted-foreground">
                  {Math.round(view.zoom * 100)}%
                </span>
                <Button type="button" variant="ghost" size="sm" className="h-7 w-7 p-0"
                  onClick={() => zoomBy(ZOOM_STEP)} disabled={view.zoom >= MAX_ZOOM - 1e-4}
                  aria-label="Zoom into topology" title="Zoom in">
                  <ZoomIn className="size-3.5" />
                </Button>
                <Button type="button" variant="ghost" size="sm" className="h-7 w-7 p-0"
                  onClick={resetZoom} disabled={view.zoom === 1 && view.pan.x === 0 && view.pan.y === 0}
                  aria-label="Reset topology zoom" title="Reset zoom">
                  <RotateCcw className="size-3.5" />
                </Button>
              </div>
              <p className="pointer-events-none absolute bottom-2 left-3 text-[10px] text-muted-foreground/80">
                Scroll or use the buttons to zoom{view.zoom > 1 ? " · drag to pan" : ""}
              </p>
            </div>
            {result && <p className="mt-2 text-xs font-medium text-sky-300">{result.caption}</p>}
          </CardContent>
        </Card>

        <div className="flex min-w-0 flex-col gap-4">
          <Card>
            <CardHeader><CardTitle>Traverse & connectivity</CardTitle></CardHeader>
            <CardContent className="space-y-2">
              <div className="grid grid-cols-2 gap-2 text-xs">
                <label className="col-span-2 flex flex-col gap-1">
                  <span className="text-muted-foreground">Algorithm</span>
                  <select className="rounded-md border border-border bg-background px-2 py-1.5" value={algo} onChange={(e) => setAlgo(Number(e.target.value))}>
                    <option value={0}>BFS traversal</option>
                    <option value={1}>DFS traversal</option>
                    <option value={2}>Dijkstra shortest path</option>
                    <option value={3}>Prim minimum spanning tree</option>
                    <option value={4}>Connected components</option>
                  </select>
                </label>
                <label className="flex flex-col gap-1">
                  <span className="text-muted-foreground">Source / start</span>
                  <select className="rounded-md border border-border bg-background px-2 py-1.5" value={source} onChange={(e) => setSource(Number(e.target.value))}>
                    {s.devices.map((d, i) => <option key={d.id} value={i}>{d.id}</option>)}
                  </select>
                </label>
                <label className="flex flex-col gap-1">
                  <span className="text-muted-foreground">Destination</span>
                  <select className="rounded-md border border-border bg-background px-2 py-1.5 disabled:opacity-40" value={dest} disabled={algo !== 2} onChange={(e) => setDest(Number(e.target.value))}>
                    {s.devices.map((d, i) => <option key={d.id} value={i}>{d.id}</option>)}
                  </select>
                </label>
              </div>
              <div className="flex gap-2">
                <Button size="sm" className="flex-1" onClick={runAlgorithm}>Run algorithm</Button>
                <Button variant="outline" size="sm" onClick={() => setResult(null)}>Clear highlight</Button>
              </div>
              <pre className="max-h-[220px] overflow-auto rounded-lg border border-border/60 bg-background/60 p-3 font-mono text-[11px] whitespace-pre-wrap text-muted-foreground">
{result ? result.lines.join("\n") : "Choose an algorithm and press Run.\nVisited nodes, tree links or the shortest path glow on the map."}
              </pre>
            </CardContent>
          </Card>

          <Card className="min-h-0 flex-1">
            <CardHeader><CardTitle>Structures</CardTitle></CardHeader>
            <CardContent>
              <Tabs defaultValue="devices">
                <TabsList className="w-full">
                  <TabsTrigger value="devices">Devices ({s.devices.length})</TabsTrigger>
                  <TabsTrigger value="links">Links ({links.length})</TabsTrigger>
                </TabsList>
                <TabsContent value="devices">
                  <div className="max-h-[240px] overflow-auto text-xs">
                    <table className="w-full">
                      <thead className="text-left text-muted-foreground"><tr><th className="py-1">Device</th><th>Type</th><th>IP</th><th>State</th><th>Links</th></tr></thead>
                      <tbody>
                        {s.devices.map((d, i) => {
                          let deg = 0;
                          for (let n = d.head; n; n = n.next) deg++;
                          return (
                            <tr key={d.id} className={`cursor-pointer border-t border-border/40 ${selected === i ? "bg-sky-500/10" : ""}`} onClick={() => setSelected(i)}>
                              <td className="py-1.5 font-medium">{d.id}</td>
                              <td>{TYPE_NAMES[d.type]}</td>
                              <td className="font-mono">{d.ip}</td>
                              <td className={d.online ? "text-emerald-400" : "text-rose-400"}>{d.online ? "Online" : "Offline"}</td>
                              <td>{deg}</td>
                            </tr>
                          );
                        })}
                      </tbody>
                    </table>
                  </div>
                </TabsContent>
                <TabsContent value="links">
                  <div className="max-h-[240px] overflow-auto text-xs">
                    <table className="w-full">
                      <thead className="text-left text-muted-foreground"><tr><th className="py-1">A</th><th>B</th><th>Latency</th><th>State</th><th /></tr></thead>
                      <tbody>
                        {links.map((l) => (
                          <tr key={`${l.a}-${l.b}`} className="border-t border-border/40">
                            <td className="py-1.5">{s.devices[l.a].id}</td>
                            <td>{s.devices[l.b].id}</td>
                            <td className="font-mono">{l.latency} ms</td>
                            <td className={l.active ? "text-emerald-400" : "text-rose-400"}>{l.active ? "UP" : "CUT"}</td>
                            <td className="text-right">
                              <Button variant="ghost" size="sm" className="h-6 px-2 text-[10px]"
                                onClick={() => { act(() => core.setLinkActive(s.devices[l.a].id, s.devices[l.b].id, !l.active)); }}>
                                {l.active ? "Cut" : "Restore"}
                              </Button>
                              <Button variant="ghost" size="sm" className="h-6 px-2 text-[10px] text-rose-300"
                                onClick={() => { act(() => core.removeLink(s.devices[l.a].id, s.devices[l.b].id)); }}>
                                Remove
                              </Button>
                            </td>
                          </tr>
                        ))}
                      </tbody>
                    </table>
                  </div>
                </TabsContent>
              </Tabs>
            </CardContent>
          </Card>
        </div>
      </div>

      <Dialog open={addDeviceOpen} onOpenChange={setAddDeviceOpen}>
        <DialogContent>
          <DialogHeader><DialogTitle>Add device</DialogTitle></DialogHeader>
          <div className="grid gap-3">
            <label className="grid gap-1 text-xs"><span className="text-muted-foreground">Device ID</span>
              <Input value={newId} onChange={(e) => setNewId(e.target.value)} placeholder="e.g. test-router" /></label>
            <label className="grid gap-1 text-xs"><span className="text-muted-foreground">IP address</span>
              <Input value={newIp} onChange={(e) => setNewIp(e.target.value)} placeholder="e.g. 10.0.9.1" /></label>
            <label className="grid gap-1 text-xs"><span className="text-muted-foreground">Type</span>
              <select className="rounded-md border border-border bg-background px-2 py-1.5" value={newType} onChange={(e) => setNewType(Number(e.target.value))}>
                {TYPE_NAMES.map((t, i) => <option key={t} value={i}>{t}</option>)}
              </select></label>
          </div>
          <DialogFooter>
            <Button variant="outline" onClick={() => setAddDeviceOpen(false)}>Cancel</Button>
            <Button onClick={addDevice}>Add device</Button>
          </DialogFooter>
        </DialogContent>
      </Dialog>

      <Dialog open={addLinkOpen} onOpenChange={setAddLinkOpen}>
        <DialogContent>
          <DialogHeader><DialogTitle>Add link</DialogTitle></DialogHeader>
          <div className="grid gap-3">
            <label className="grid gap-1 text-xs"><span className="text-muted-foreground">First device</span>
              <select className="rounded-md border border-border bg-background px-2 py-1.5" value={linkA} onChange={(e) => setLinkA(Number(e.target.value))}>
                {s.devices.map((d, i) => <option key={d.id} value={i}>{d.id}</option>)}
              </select></label>
            <label className="grid gap-1 text-xs"><span className="text-muted-foreground">Second device</span>
              <select className="rounded-md border border-border bg-background px-2 py-1.5" value={linkB} onChange={(e) => setLinkB(Number(e.target.value))}>
                {s.devices.map((d, i) => <option key={d.id} value={i}>{d.id}</option>)}
              </select></label>
            <label className="grid gap-1 text-xs"><span className="text-muted-foreground">Latency (ms)</span>
              <Input type="number" min={1} max={1000} value={latency} onChange={(e) => setLatency(Number(e.target.value))} /></label>
          </div>
          <DialogFooter>
            <Button variant="outline" onClick={() => setAddLinkOpen(false)}>Cancel</Button>
            <Button onClick={addNewLink}>Add link</Button>
          </DialogFooter>
        </DialogContent>
      </Dialog>
    </div>
  );
}
