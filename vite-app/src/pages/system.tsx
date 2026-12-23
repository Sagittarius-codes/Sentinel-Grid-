import { useRef, useState } from "react";
import * as core from "@/sim/core";
import { act, loadState, resetAll } from "@/sim/store";
import { useSim } from "@/hooks/use-sim";
import { useToast } from "@/components/toast";
import { Badge } from "@/components/ui/badge";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";

const FILE_CONTENTS: Record<string, string> = {
  "devices.txt": "Device count, then id ip type online for every device",
  "edges.txt": "Undirected link count, then a b latency active",
  "events.txt": "All events: id, IPs, devices, time, type, service, severity",
  "rules.txt": "Duplicate interval and the six rules (threshold, window, severity, enabled)",
  "blacklist.txt": "Suspicious indicators stored in the suspicious trie",
  "alerts.txt": "Alert count, suppressed count, simNow and every alert record",
};

function downloadText(name: string, text: string) {
  const blob = new Blob([text], { type: "text/plain" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = name;
  a.click();
  URL.revokeObjectURL(url);
}

export function SystemPage() {
  useSim();
  const toast = useToast();
  const s = core.state;
  const [log, setLog] = useState<string[]>([]);
  const [banner, setBanner] = useState("No system action performed yet in this session.");
  const inputRef = useRef<HTMLInputElement>(null);

  const append = (line: string) => setLog((prev) => [`[${new Date().toLocaleTimeString()}] ${line}`, ...prev].slice(0, 40));

  const files = core.serializeState();
  const bundle = JSON.stringify({ app: "sentinel-grid", version: 1, files }, null, 2);

  const saveBundle = () => {
    downloadText("sentinel-grid-state.json", bundle);
    setBanner("SAVE OK — sentinel-grid-state.json downloaded (the six text files in one bundle).");
    append("Saved state bundle (devices, edges, events, rules, blacklist, alerts).");
    toast("State bundle downloaded.");
  };

  const onFile = async (file: File | undefined) => {
    if (!file) return;
    try {
      const parsed = JSON.parse(await file.text()) as { files?: Record<string, string> } & Record<string, string>;
      const payload = parsed.files ?? parsed;
      const res = loadState(payload);
      setBanner(`${res.ok ? "LOAD OK" : "LOAD FAILED"} — ${res.message}`);
      append(`${res.ok ? "loadAll" : "load failed"}: ${res.message}`);
      toast(res.message);
    } catch {
      setBanner("LOAD FAILED — the selected file is not a Sentinel Grid state bundle.");
      append("load failed: invalid JSON bundle.");
      toast("Invalid state bundle.");
    } finally {
      if (inputRef.current) inputRef.current.value = "";
    }
  };

  const links = (() => {
    let n = 0;
    let cut = 0;
    for (let i = 0; i < s.devices.length; i++)
      for (let e = s.devices[i].head; e; e = e.next)
        if (i < e.to) { n++; if (!e.active) cut++; }
    return { n, cut };
  })();

  const diagnostics: Array<[string, string]> = [
    ["Topology", `${core.onlineDeviceCount()} / ${s.devices.length} devices online`],
    ["Links", `${links.n} (${links.cut} cut)`],
    ["Event array", `${s.events.length} / ${core.MAX_EVENTS} slots`],
    ["Incoming FIFO queue", `${core.queueSize()} pending`],
    ["Hash table", `${s.hashEntryCount} entries · ${core.hashUsedBuckets()} / ${core.HASH_SIZE} buckets · longest chain ${core.hashMaxChainLength()}`],
    ["AVL time index", s.avlRoot ? `${core.avlNodeCount()} nodes · height ${core.avlHeight(s.avlRoot)} · root ${core.formatSimTime(s.avlRoot.time)}` : "empty"],
    ["Observed-IP trie", `${core.trieKeyCount(s.ipTrie)} keys · ${core.trieNodeCount(s.ipTrie)} nodes`],
    ["Suspicious trie", `${core.trieKeyCount(s.suspiciousTrie)} keys · ${core.trieNodeCount(s.suspiciousTrie)} nodes`],
    ["Alerts", `${s.alerts.length} total · ${core.alertHeapSize()} in priority queue · ${s.suppressedAlertCount} suppressed`],
    ["Analysts", `${core.analystRingSize()} in circular ring (5 slots)`],
    ["History stack", `${s.historyCount} entries`],
    ["Simulated clock", `${s.simNow} min (simNow)`],
  ];

  return (
    <div className="flex flex-col gap-4">
      <Card>
        <CardContent className="flex flex-wrap items-center gap-2 py-3">
          <span className="text-sm font-semibold">State & persistence</span>
          <span className="text-[11px] text-muted-foreground">Six plain-text files bundled as JSON · simulated data only</span>
          <span className="flex-1" />
          <Button size="sm" onClick={saveBundle}>Save state</Button>
          <Button variant="outline" size="sm" onClick={() => inputRef.current?.click()}>Load state</Button>
          <Button variant="destructive" size="sm" onClick={() => {
            resetAll();
            setBanner("All state reset: default topology restored, events/queue/indexes cleared, rules/indicators/analysts/alerts reset and history cleared.");
            append("reset: default state restored.");
            toast("Default state restored.");
          }}>Reset all state</Button>
          <input ref={inputRef} type="file" accept=".json,application/json" className="hidden" onChange={(e) => void onFile(e.target.files?.[0])} />
        </CardContent>
      </Card>

      <div className="rounded-lg border border-border/60 bg-muted/40 px-3 py-2 text-[11px] text-muted-foreground">{banner}</div>

      <div className="grid gap-4 xl:grid-cols-[3fr_2fr]">
        <div className="flex min-w-0 flex-col gap-4">
          <Card>
            <CardHeader><CardTitle>Persistence files</CardTitle></CardHeader>
            <CardContent>
              <table className="w-full text-xs">
                <thead className="text-left text-muted-foreground"><tr><th className="py-1">File</th><th>Contents</th><th>Status</th><th /></tr></thead>
                <tbody>
                  {core.SAVE_FILES.map((name) => {
                    const size = new TextEncoder().encode(files[name] ?? "").length;
                    return (
                      <tr key={name} className="border-t border-border/40">
                        <td className="py-1.5 font-mono">{name}</td>
                        <td className="text-muted-foreground">{FILE_CONTENTS[name]}</td>
                        <td><Badge variant="outline" className="border-emerald-500/30 bg-emerald-500/10 text-emerald-300">in memory · {size} bytes</Badge></td>
                        <td className="text-right"><Button variant="ghost" size="sm" className="h-6 px-2 text-[10px]" onClick={() => downloadText(name, files[name] ?? "")}>Download</Button></td>
                      </tr>
                    );
                  })}
                </tbody>
              </table>
              <p className="mt-2 text-[10px] text-muted-foreground">Reports are generated on demand from other pages: incident_&lt;ip&gt;.txt (Investigation), report_daily_D&lt;day&gt;.txt and report_weekly.txt (Analytics).</p>
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Session action log</CardTitle></CardHeader>
            <CardContent>
              <pre className="min-h-[84px] max-h-[150px] overflow-auto rounded-lg border border-border/60 bg-background/60 p-3 font-mono text-[10px] whitespace-pre-wrap text-muted-foreground">
{log.length ? log.join("\n") : "Save / load / reset results are logged here as well as shown above."}
              </pre>
            </CardContent>
          </Card>
        </div>

        <div className="flex flex-col gap-4">
          <Card>
            <CardHeader><CardTitle>Runtime diagnostics</CardTitle></CardHeader>
            <CardContent className="space-y-1.5 text-xs">
              {diagnostics.map(([k, v]) => (
                <div key={k} className="flex justify-between gap-3">
                  <span className="text-muted-foreground">{k}</span>
                  <span className="text-right font-mono text-[11px]">{v}</span>
                </div>
              ))}
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Simulation options</CardTitle></CardHeader>
            <CardContent className="space-y-2">
              <Button variant="outline" size="sm" className="w-full" onClick={() => {
                act(() => core.rebuildIndexesFromEvents());
                setBanner(`Indexes rebuilt from events[]: ${s.hashEntryCount} hash entries, ${core.avlNodeCount()} AVL nodes, ${core.trieKeyCount(s.ipTrie)} trie keys; incoming queue emptied.`);
                append("rebuildIndexesFromEvents().");
                toast("Indexes rebuilt from the event array.");
              }}>Rebuild all indexes from the event array</Button>
              <Button variant="outline" size="sm" className="w-full" onClick={() => {
                act(() => core.initTopology());
                setBanner(`Default topology restored: ${s.devices.length} devices, ${core.onlineDeviceCount()} online.`);
                append("initTopology(): default topology restored.");
                toast("Default seeded topology restored.");
              }}>Restore default 16-device topology only</Button>
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Data notice</CardTitle></CardHeader>
            <CardContent className="text-[11px] leading-relaxed text-muted-foreground">
              Sentinel Grid is a <span className="font-semibold text-foreground">simulation</span>. Every device, IP address, event, alert and analyst is generated
              in-process using seed <span className="font-mono text-sky-400">20261223u</span>; no sockets are opened and no real network traffic is inspected.
              The web GUI is a TypeScript port of the Phase 1 C++ core and mirrors its data structures.
            </CardContent>
          </Card>
        </div>
      </div>
    </div>
  );
}
