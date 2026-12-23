import { useMemo, useState } from "react";
import * as core from "@/sim/core";
import { act, generate, processQueue } from "@/sim/store";
import { useSim } from "@/hooks/use-sim";
import { useToast } from "@/components/toast";
import { Badge } from "@/components/ui/badge";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { Input } from "@/components/ui/input";
import { severityBg, formatTime } from "@/lib/labels";

type ViewMode = { kind: "all" } | { kind: "id"; id: number } | { kind: "ip"; ip: string } | { kind: "filtered"; type: number; severity: number; day: number };

const MAX_ROWS = 400;

export function EventsPage() {
  useSim();
  const toast = useToast();
  const s = core.state;

  const [ip, setIp] = useState("203.0.113.66");
  const [id, setId] = useState(1083);
  const [type, setType] = useState(-1);
  const [severity, setSeverity] = useState(0);
  const [day, setDay] = useState(0);
  const [mode, setMode] = useState<ViewMode>({ kind: "all" });
  const [selectedRow, setSelectedRow] = useState(-1);

  const rows = useMemo(() => {
    if (mode.kind === "id") {
      const idx = core.linearSearchEventById(mode.id);
      return idx === -1 ? [] : [idx];
    }
    if (mode.kind === "ip") return core.collectEventsForIp(mode.ip);
    if (mode.kind === "filtered") {
      const start = (mode.day - 1) * core.MINUTES_PER_DAY;
      const end = start + core.MINUTES_PER_DAY - 1;
      return s.events
        .map((e, i) => ({ e, i }))
        .filter(({ e }) => (mode.type < 0 || e.type === mode.type)
          && (mode.severity < 1 || e.severity === mode.severity)
          && (mode.day < 1 || (e.time >= start && e.time <= end)))
        .map(({ i }) => i);
    }
    return s.events.map((_, i) => i);
  }, [mode, s.events]);

  const viewLabel = () => {
    switch (mode.kind) {
      case "id": return rows.length ? `Found event #${mode.id} at array position ${rows[0]} (linear search)` : `No event with ID ${mode.id}.`;
      case "ip": {
        const entry = core.hashFind(mode.ip);
        return entry ? `Activity for ${mode.ip} (alerts linked: ${entry.alertCount}) — ${rows.length} events, oldest first`
          : `No indexed activity for ${mode.ip}.`;
      }
      case "filtered": return `Filtered events (${mode.type < 0 ? "any type" : core.eventTypeName(mode.type)} · ${mode.severity === 0 ? "any severity" : core.severityName(mode.severity)} · ${mode.day === 0 ? "all days" : `Day ${mode.day}`}) — ${rows.length} matching event(s)`;
      default: return `All events in chronological order (${s.events.length} events · sorted by time, then ID)`;
    }
  };

  const selected = selectedRow >= 0 && selectedRow < rows.length ? s.events[rows[selectedRow]] : null;
  const shown = rows.slice(0, MAX_ROWS);

  const chainLines = useMemo(() => {
    const lines: string[] = [];
    if (s.hashEntryCount > 0) {
      lines.push(`${core.HASH_SIZE} buckets · ${s.hashEntryCount} IP entries · ${core.hashUsedBuckets()} used · longest chain ${core.hashMaxChainLength()}`);
      for (let b = 0; b < core.HASH_SIZE; b++) {
        let e = s.hashTable[b];
        if (!e) continue;
        const parts: string[] = [];
        for (; e; e = e.next) {
          let n = 0;
          for (let p = e.events; p; p = p.next) n++;
          parts.push(`${e.key} (${n})`);
        }
        lines.push(`[${String(b).padStart(3, "0")}] ${parts.join(" -> ")}`);
      }
    } else {
      lines.push("All buckets are empty. Process the event queue first.");
    }
    return lines;
  }, [s.hashTable, s.hashEntryCount]);

  return (
    <div className="flex flex-col gap-4">
      <Card>
        <CardContent className="flex flex-wrap items-center gap-2 py-3">
          <Button size="sm" onClick={() => { generate(); toast("Generated 1,200 deterministic events into the FIFO queue."); }}>Generate 1,200 events</Button>
          <Button variant="outline" size="sm" onClick={() => { processQueue(); toast("Incoming queue processed into hash table, AVL tree and trie."); }}>Process Queue</Button>
          <span className="ml-auto text-[11px] text-muted-foreground">
            {s.events.length === 0 ? "No events generated yet."
              : core.queueSize() > 0 ? `${core.queueSize()} event(s) waiting in the FIFO queue`
              : `${s.events.length} event(s) · all indexed (queue empty)`}
          </span>
        </CardContent>
      </Card>

      <div className="grid gap-4 xl:grid-cols-[1fr_340px]">
        <Card className="min-w-0">
          <CardContent className="space-y-3 pt-4">
            <div className="flex flex-wrap items-center gap-2">
              <Input value={ip} onChange={(e) => setIp(e.target.value)} onKeyDown={(e) => { if (e.key === "Enter") setMode({ kind: "ip", ip: ip.trim() }); }} placeholder="IP address, e.g. 203.0.113.66" className="max-w-[220px]" />
              <Button variant="outline" size="sm" onClick={() => setMode({ kind: "ip", ip: ip.trim() })}>Search IP (hash)</Button>
              <span className="mx-1 h-5 w-px bg-border" />
              <Input type="number" value={id} onChange={(e) => setId(Number(e.target.value))} className="max-w-[110px]" />
              <Button variant="outline" size="sm" onClick={() => setMode({ kind: "id", id })}>Find ID (linear)</Button>
            </div>
            <div className="flex flex-wrap items-center gap-2 text-xs">
              <span className="text-muted-foreground">Quick filters:</span>
              <select className="rounded-md border border-border bg-background px-2 py-1.5" value={type} onChange={(e) => setType(Number(e.target.value))}>
                <option value={-1}>Any type</option>
                {Array.from({ length: core.EVENT_TYPE_COUNT }, (_, t) => <option key={t} value={t}>{core.eventTypeName(t)}</option>)}
              </select>
              <select className="rounded-md border border-border bg-background px-2 py-1.5" value={severity} onChange={(e) => setSeverity(Number(e.target.value))}>
                <option value={0}>Any severity</option>
                {[1, 2, 3, 4].map((sv) => <option key={sv} value={sv}>{core.severityName(sv)}</option>)}
              </select>
              <select className="rounded-md border border-border bg-background px-2 py-1.5" value={day} onChange={(e) => setDay(Number(e.target.value))}>
                <option value={0}>Any day</option>
                {[1, 2, 3, 4, 5, 6, 7].map((d) => <option key={d} value={d}>Day {d}</option>)}
              </select>
              <Button variant="outline" size="sm" onClick={() => setMode({ kind: "filtered", type, severity, day })}>Apply filters</Button>
              <Button variant="ghost" size="sm" onClick={() => setMode({ kind: "all" })}>Show all events</Button>
            </div>

            <p className="text-[11px] font-semibold text-sky-300">{viewLabel()}</p>

            <div className="max-h-[430px] overflow-auto rounded-lg border border-border/60">
              <table className="w-full text-[11px]">
                <thead className="sticky top-0 bg-card text-left text-muted-foreground">
                  <tr>
                    <th className="px-2 py-1.5">Time</th><th>ID</th><th>Type</th><th>Severity</th><th>Source IP</th>
                    <th>Destination IP</th><th>Service</th><th>Source device</th><th>Destination device</th>
                  </tr>
                </thead>
                <tbody>
                  {shown.map((ei, r) => {
                    const e = s.events[ei];
                    return (
                      <tr key={r} onClick={() => setSelectedRow(r)} className={`cursor-pointer border-t border-border/40 ${selectedRow === r ? "bg-sky-500/10" : "hover:bg-muted/40"}`}>
                        <td className="px-2 py-1 font-mono">{formatTime(e.time)}</td>
                        <td className="font-mono">{e.id}</td>
                        <td>{core.eventTypeName(e.type)}</td>
                        <td><Badge variant="outline" className={severityBg[e.severity]}>{core.severityName(e.severity)}</Badge></td>
                        <td className="font-mono">{e.srcIp}</td>
                        <td className="font-mono">{e.dstIp}</td>
                        <td className="font-mono">{e.service || "—"}</td>
                        <td>{e.srcDevice}</td>
                        <td>{e.dstDevice}</td>
                      </tr>
                    );
                  })}
                  {shown.length === 0 && <tr><td colSpan={9} className="px-3 py-6 text-center text-muted-foreground">No events in the current view.</td></tr>}
                </tbody>
              </table>
            </div>
            <div className="flex items-center justify-between text-[11px] text-muted-foreground">
              <span>{rows.length > MAX_ROWS ? `Showing the first ${MAX_ROWS} of ${rows.length} rows.` : rows.length === 0 ? "No events in the current view." : `Showing ${rows.length} event(s).`}</span>
              <span>Click a row to inspect an event.</span>
            </div>
            <div className="min-h-[38px] rounded-lg border border-border/60 bg-background/60 px-3 py-2 font-mono text-[11px] text-muted-foreground">
              {selected ? `Event #${selected.id} · ${formatTime(selected.time)} · ${core.eventTypeName(selected.type)} · ${core.severityName(selected.severity)} | ${selected.srcIp} -> ${selected.dstIp} · ${selected.srcDevice} -> ${selected.dstDevice} · service: ${selected.service || "—"}` : "Select a row to inspect an event."}
            </div>
          </CardContent>
        </Card>

        <div className="flex flex-col gap-4">
          <Card>
            <CardHeader><CardTitle>Index health</CardTitle></CardHeader>
            <CardContent className="space-y-1.5 text-xs">
              {[
                ["Events in array", s.events.length === 0 ? "0" : `${s.events.length} · ${core.avlNodeCount()} stamps`],
                ["FIFO queue", core.queueSize() > 0 ? `${core.queueSize()} pending` : "empty"],
                ["Hash table", s.hashEntryCount === 0 ? "empty" : `${s.hashEntryCount} IPs · ${core.hashUsedBuckets()}/${core.HASH_SIZE} buckets`],
                ["Longest chain", s.hashEntryCount === 0 ? "0" : String(core.hashMaxChainLength())],
                ["AVL time index", s.avlRoot ? `${core.avlNodeCount()} nodes · h ${core.avlHeight(s.avlRoot)}` : "empty"],
                ["AVL root", s.avlRoot ? `${formatTime(s.avlRoot.time)} · balance ${core.avlBalance(s.avlRoot)}` : "—"],
                ["Observed-IP trie", core.trieKeyCount(s.ipTrie) === 0 ? "empty" : `${core.trieKeyCount(s.ipTrie)} keys · ${core.trieNodeCount(s.ipTrie)} nodes`],
              ].map(([k, v]) => (
                <div key={k} className="flex justify-between gap-2"><span className="text-muted-foreground">{k}</span><span className="text-right font-medium">{v}</span></div>
              ))}
              <Button variant="outline" size="sm" className="mt-2 w-full"
                onClick={() => {
                  if (!s.avlRoot) { toast("AVL tree is empty — process the event queue first."); return; }
                  const idx = core.linearSearchEventById(id);
                  if (idx < 0) { toast(`Event ID ${id} not found.`); return; }
                  const time = s.events[idx].time;
                  toast(act(() => core.avlRemove(time, idx))
                    ? `Removed event ${id} from AVL node ${formatTime(time)} (the node stays if other events share that timestamp).`
                    : `Event ${id} was not in the time index.`);
                }}>
                Remove event #{id} from AVL index
              </Button>
            </CardContent>
          </Card>

          <Card className="min-h-0 flex-1">
            <CardHeader><CardTitle>Hash buckets & chains</CardTitle></CardHeader>
            <CardContent>
              <pre className="max-h-[280px] overflow-auto rounded-lg border border-border/60 bg-background/60 p-3 font-mono text-[10px] whitespace-pre-wrap text-muted-foreground">
{chainLines.join("\n")}
              </pre>
            </CardContent>
          </Card>
        </div>
      </div>
    </div>
  );
}
