import { useMemo, useState } from "react";
import * as core from "@/sim/core";
import { useSim } from "@/hooks/use-sim";
import { useToast } from "@/components/toast";
import { Badge } from "@/components/ui/badge";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { Input } from "@/components/ui/input";
import { Tabs, TabsContent, TabsList, TabsTrigger } from "@/components/ui/tabs";
import { severityBg, statusBg, formatTime, percent } from "@/lib/labels";

const QUICK_IPS = ["203.0.113.66", "198.51.100.23", "192.0.2.77", "10.0.1.13"];
const QUICK_PREFIXES = ["10.0.1.", "10.0.2.", "198.51.100.", "203.0.113."];

export function InvestigationPage() {
  useSim();
  const toast = useToast();
  const s = core.state;

  // ---- tab 1: IP activity ----
  const [ipInput, setIpInput] = useState("203.0.113.66");
  const [ipSearched, setIpSearched] = useState("203.0.113.66");
  const ipEvents = useMemo(() => (ipSearched ? core.collectEventsForIp(ipSearched) : []), [ipSearched, s.events]);
  const ipEntry = ipSearched ? core.hashFind(ipSearched) : null;
  const ipAlerts = useMemo(() => s.alerts.filter((a) => a.srcIp === ipSearched), [s.alerts, ipSearched]);

  // ---- tab 2: trie / paths ----
  const [prefixInput, setPrefixInput] = useState("10.0.1.");
  const [prefixSearched, setPrefixSearched] = useState("10.0.1.");
  const [neighborId, setNeighborId] = useState(s.devices[6]?.id ?? "ws-04");
  const [pathFrom, setPathFrom] = useState(s.devices[6]?.id ?? "ws-04");
  const [pathTo, setPathTo] = useState(s.devices[9]?.id ?? "web-server");
  const prefixMatches = useMemo(() => (prefixSearched ? core.triePrefixSearch(s.ipTrie, prefixSearched, 128) : []), [prefixSearched, s.ipTrie]);

  const neighbors = useMemo(() => {
    const idx = core.findDevice(neighborId);
    if (idx < 0) return { lines: ["Device not found."], involved: 0 };
    const d = s.devices[idx];
    const lines = [`Devices linked to ${d.id} (adjacency list):`, `  ${d.id} · ${core.deviceTypeName(d.type)} · ${d.ip} · ${d.online ? "ONLINE" : "OFFLINE"}`, ""];
    let links = 0;
    for (let n = d.head; n; n = n.next) {
      const other = s.devices[n.to];
      lines.push(`  ${other.id.padEnd(16)}${core.deviceTypeName(other.type).padEnd(12)}${n.latency} ms link ${n.active ? "UP" : "CUT"}, neighbor ${other.online ? "ONLINE" : "OFFLINE"}`);
      links++;
    }
    if (links === 0) lines.push("  (no links)");
    const involved = s.events.filter((e) => e.srcDevice === d.id || e.dstDevice === d.id).length;
    lines.push("", `Events where this device is source or destination: ${involved}`);
    return { lines, involved };
  }, [neighborId, s.devices, s.events]);

  const path = useMemo(() => {
    const src = core.findDevice(pathFrom);
    const dst = core.findDevice(pathTo);
    if (src < 0 || dst < 0) return { lines: ["Device not found."] };
    const dist: number[] = new Array(core.MAX_DEVICES).fill(-1);
    const parent: number[] = new Array(core.MAX_DEVICES).fill(-1);
    const order: number[] = new Array(core.MAX_DEVICES).fill(0);
    const n = core.graphDijkstra(src, dist, parent, order);
    if (n === 0) return { lines: [`Source device ${s.devices[src].id} is offline; no path can start there.`] };
    const lines = [`Dijkstra from ${s.devices[src].id} — settled nodes:`];
    for (let i = 0; i < n; i++) {
      const v = order[i];
      lines.push(`  ${s.devices[v].id.padEnd(16)}${dist[v] === -1 ? "-" : `${dist[v]} ms`}`);
    }
    lines.push("");
    if (dist[dst] === -1) lines.push(`No active path from ${s.devices[src].id} to ${s.devices[dst].id}.`);
    else lines.push(`Path: ${core.buildPath(src, dst, parent)} (${dist[dst]} ms)`);
    return { lines };
  }, [pathFrom, pathTo, s.devices]);

  // ---- tab 3: suspicious timeline ----
  const timeline = useMemo(() => core.collectSuspiciousTimeline(), [s.events, s.avlRoot]);

  // ---- tab 4: rankings + report ----
  const volumes = useMemo(() => core.rankDeviceVolumes(), [s.devices, s.events]);
  const totalVolume = volumes.reduce((acc, v) => acc + v.score, 0);
  const [reportIp, setReportIp] = useState("203.0.113.66");
  const [reportText, setReportText] = useState<string | null>(null);

  const downloadReport = () => {
    const text = reportText ?? core.buildIncidentReport(reportIp);
    const blob = new Blob([text], { type: "text/plain" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = core.incidentReportFileName(reportIp);
    a.click();
    URL.revokeObjectURL(url);
    toast(`Incident report downloaded for ${reportIp}.`);
  };

  const eventTable = (idx: number[], emptyText: string) => (
    <div className="max-h-[380px] overflow-auto rounded-lg border border-border/60">
      <table className="w-full text-[11px]">
        <thead className="sticky top-0 bg-card text-left text-muted-foreground">
          <tr><th className="px-2 py-1.5">Time</th><th>ID</th><th>Type</th><th>Severity</th><th>Source IP</th><th>Destination IP</th><th>Service</th></tr>
        </thead>
        <tbody>
          {idx.map((ei) => {
            const e = s.events[ei];
            return (
              <tr key={ei} className="border-t border-border/40">
                <td className="px-2 py-1 font-mono">{formatTime(e.time)}</td>
                <td className="font-mono">{e.id}</td>
                <td>{core.eventTypeName(e.type)}</td>
                <td><Badge variant="outline" className={severityBg[e.severity]}>{core.severityName(e.severity)}</Badge></td>
                <td className="font-mono">{e.srcIp}</td>
                <td className="font-mono">{e.dstIp}</td>
                <td className="font-mono">{e.service || "—"}</td>
              </tr>
            );
          })}
          {idx.length === 0 && <tr><td colSpan={7} className="px-3 py-6 text-center text-muted-foreground">{emptyText}</td></tr>}
        </tbody>
      </table>
    </div>
  );

  return (
    <Tabs defaultValue="ip">
      <TabsList>
        <TabsTrigger value="ip">IP Activity (hash table)</TabsTrigger>
        <TabsTrigger value="trie">Trie & Paths</TabsTrigger>
        <TabsTrigger value="timeline">Suspicious Timeline (AVL)</TabsTrigger>
        <TabsTrigger value="reports">Reports & Rankings</TabsTrigger>
      </TabsList>

      <TabsContent value="ip" className="space-y-3 pt-3">
        <div className="flex flex-wrap items-center gap-2">
          <span className="text-sm font-semibold">Source IP</span>
          <Input value={ipInput} onChange={(e) => setIpInput(e.target.value)} onKeyDown={(e) => { if (e.key === "Enter") setIpSearched(ipInput.trim()); }} className="max-w-[210px] font-mono" />
          <Button size="sm" onClick={() => setIpSearched(ipInput.trim())}>Search IP (hash table)</Button>
          <span className="ml-2 text-[11px] text-muted-foreground">Quick picks:</span>
          {QUICK_IPS.map((q) => <Button key={q} variant="outline" size="sm" className="h-6 px-2 font-mono text-[10px]" onClick={() => { setIpInput(q); setIpSearched(q); }}>{q}</Button>)}
        </div>
        <p className="text-xs font-semibold text-sky-300">
          {ipSearched === "" ? "Enter an IP address and search."
            : ipEntry ? `${ipEvents.length} indexed events · ${ipEntry.alertCount} alerts linked · suspicious source: ${core.isSuspiciousSource(ipSearched) ? "YES" : "no"} · trie prefix match: ${core.trieContainsPrefix(s.suspiciousTrie, ipSearched) ? "yes" : "no"}`
            : `No indexed activity for ${ipSearched}. The hash table contains no entry for this IP.`}
        </p>
        <div className="grid gap-3 xl:grid-cols-[1fr_360px]">
          <Card className="min-w-0">
            <CardHeader><CardTitle>Indexed event activity — chronological (oldest first)</CardTitle></CardHeader>
            <CardContent>{eventTable(ipEvents, "No indexed activity for this IP.")}</CardContent>
          </Card>
          <Card>
            <CardHeader><CardTitle>Alerts linked to this IP ({ipAlerts.length})</CardTitle></CardHeader>
            <CardContent className="max-h-[420px] overflow-auto p-0">
              <table className="w-full text-[11px]">
                <thead className="text-left text-muted-foreground"><tr><th className="px-3 py-1.5">#</th><th>Severity</th><th>Rule</th><th>Status</th><th>Analyst</th></tr></thead>
                <tbody>
                  {ipAlerts.map((a) => (
                    <tr key={a.id} className="border-t border-border/40">
                      <td className="px-3 py-1 font-mono">#{a.id}</td>
                      <td><Badge variant="outline" className={severityBg[a.severity]}>{core.severityName(a.severity)}</Badge></td>
                      <td className="font-mono" title={s.rules[a.ruleId - 1]?.name}>R{a.ruleId}</td>
                      <td><Badge variant="outline" className={statusBg[a.status]}>{core.alertStatusName(a.status)}</Badge></td>
                      <td>{a.analyst < 0 ? "Unassigned" : s.analysts[a.analyst]}</td>
                    </tr>
                  ))}
                  {ipAlerts.length === 0 && <tr><td colSpan={5} className="px-3 py-6 text-center text-muted-foreground">No alerts for this IP.</td></tr>}
                </tbody>
              </table>
            </CardContent>
          </Card>
        </div>
      </TabsContent>

      <TabsContent value="trie" className="pt-3">
        <div className="grid gap-4 xl:grid-cols-2">
          <Card>
            <CardHeader><CardTitle>Prefix search over observed IPs (trie)</CardTitle></CardHeader>
            <CardContent className="space-y-2">
              <p className="font-mono text-[11px] text-sky-200">Observed-IP trie: {core.trieKeyCount(s.ipTrie)} keys · {core.trieNodeCount(s.ipTrie)} nodes</p>
              <div className="flex gap-2">
                <Input value={prefixInput} onChange={(e) => setPrefixInput(e.target.value)} onKeyDown={(e) => { if (e.key === "Enter") setPrefixSearched(prefixInput.trim()); }} className="font-mono" placeholder="e.g. 10.0.1." />
                <Button size="sm" onClick={() => setPrefixSearched(prefixInput.trim())}>Search prefix</Button>
              </div>
              <div className="flex flex-wrap gap-1.5">
                {QUICK_PREFIXES.map((p) => <Button key={p} variant="outline" size="sm" className="h-6 px-2 font-mono text-[10px]" onClick={() => { setPrefixInput(p); setPrefixSearched(p); }}>{p}</Button>)}
              </div>
              <p className="text-[11px] font-semibold text-sky-300">
                {prefixMatches.length === 0 ? `No observed IP starts with '${prefixSearched}'.` : `Prefix '${prefixSearched}' matched ${prefixMatches.length} observed IP address(es):`}
              </p>
              <ul className="max-h-[260px] overflow-auto rounded-lg border border-border/60 bg-muted/40 p-1 font-mono text-[11px]">
                {prefixMatches.map((ip) => {
                  const e = core.hashFind(ip);
                  return <li key={ip} className="flex justify-between gap-2 px-2 py-1"><span>{ip}</span><span className="text-muted-foreground">events {core.hashEventCount(ip)} · alerts {e?.alertCount ?? 0}{core.isSuspiciousSource(ip) ? " · indicator" : ""}</span></li>;
                })}
                {prefixMatches.length === 0 && <li className="px-2 py-4 text-center text-muted-foreground">No matches.</li>}
              </ul>
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Adjacency list & path trace</CardTitle></CardHeader>
            <CardContent className="space-y-2">
              <div className="flex items-center gap-2 text-xs">
                <span className="text-muted-foreground">Device</span>
                <select className="flex-1 rounded-md border border-border bg-background px-2 py-1.5" value={neighborId} onChange={(e) => setNeighborId(e.target.value)}>
                  {s.devices.map((d) => <option key={d.id} value={d.id}>{d.id}</option>)}
                </select>
              </div>
              <pre className="max-h-[120px] overflow-auto rounded-lg border border-border/60 bg-background/60 p-2 font-mono text-[10px] whitespace-pre-wrap text-muted-foreground">{neighbors.lines.join("\n")}</pre>
              <div className="flex flex-wrap items-center gap-2 text-xs">
                <span className="text-muted-foreground">From</span>
                <select className="rounded-md border border-border bg-background px-2 py-1.5" value={pathFrom} onChange={(e) => setPathFrom(e.target.value)}>
                  {s.devices.map((d) => <option key={d.id} value={d.id}>{d.id}</option>)}
                </select>
                <span className="text-muted-foreground">To</span>
                <select className="rounded-md border border-border bg-background px-2 py-1.5" value={pathTo} onChange={(e) => setPathTo(e.target.value)}>
                  {s.devices.map((d) => <option key={d.id} value={d.id}>{d.id}</option>)}
                </select>
              </div>
              <pre className="max-h-[200px] overflow-auto rounded-lg border border-border/60 bg-background/60 p-2 font-mono text-[10px] whitespace-pre-wrap text-muted-foreground">{path.lines.join("\n")}</pre>
            </CardContent>
          </Card>
        </div>
      </TabsContent>

      <TabsContent value="timeline" className="space-y-3 pt-3">
        <p className="text-[11px] text-muted-foreground">
          Events whose source IP matches a suspicious indicator or whose service is telnet / rdp / sql, returned by an in-order AVL range query over all distinct timestamps. {timeline.length} event(s).
        </p>
        {eventTable(timeline, "No events yet — generate and process events first.")}
      </TabsContent>

      <TabsContent value="reports" className="pt-3">
        <div className="grid gap-4 xl:grid-cols-[3fr_2fr]">
          <Card className="min-w-0">
            <CardHeader className="flex items-center justify-between">
              <CardTitle>Device event volume (quick sort)</CardTitle>
              <span className="text-[11px] text-muted-foreground">{volumes.length} devices</span>
            </CardHeader>
            <CardContent>
              <table className="w-full text-xs">
                <thead className="text-left text-muted-foreground"><tr><th className="py-1">Rank</th><th>Device</th><th className="text-right">Events</th><th className="text-right">Share</th></tr></thead>
                <tbody>
                  {volumes.map((v, i) => (
                    <tr key={v.name} className="border-t border-border/40">
                      <td className="py-1.5 font-mono">#{i + 1}</td>
                      <td className={i < 3 && v.score > 0 ? "text-sky-300" : ""}>{v.name}</td>
                      <td className="text-right font-mono">{v.score}</td>
                      <td className="text-right font-mono">{percent(v.score, totalVolume)}</td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Incident investigation report</CardTitle></CardHeader>
            <CardContent className="space-y-2">
              <p className="text-[11px] text-muted-foreground">A text report for a source IP: suspicious-trie verdict, linked alerts, first/last seen and the full chronological history. Downloads as incident_&lt;ip&gt;.txt.</p>
              <div className="flex gap-2">
                <Input value={reportIp} onChange={(e) => setReportIp(e.target.value)} className="font-mono" />
                <Button size="sm" onClick={() => {
                  setReportText(core.buildIncidentReport(reportIp));
                  toast(`Incident report generated for ${reportIp}.`);
                }}>Generate report</Button>
              </div>
              {reportText && (
                <>
                  <pre className="max-h-[280px] overflow-auto rounded-lg border border-border/60 bg-muted/40 p-3 font-mono text-[10px] whitespace-pre-wrap text-muted-foreground">{reportText}</pre>
                  <Button variant="outline" size="sm" className="w-full" onClick={downloadReport}>Download {core.incidentReportFileName(reportIp)}</Button>
                </>
              )}
            </CardContent>
          </Card>
        </div>
      </TabsContent>
    </Tabs>
  );
}
