import { useState } from "react";
import * as core from "@/sim/core";
import { act, detect } from "@/sim/store";
import { useSim } from "@/hooks/use-sim";
import { useToast } from "@/components/toast";
import { KpiCard } from "@/components/kpi-card";
import { BarChart } from "@/components/bar-chart";
import { Badge } from "@/components/ui/badge";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { Input } from "@/components/ui/input";
import { severityBg } from "@/lib/labels";

export function DetectionPage() {
  useSim();
  const toast = useToast();
  const s = core.state;
  const [indicator, setIndicator] = useState("");

  const sev = core.alertSeverityCounts();
  const ruleCounts = core.alertRuleCounts();
  const highRisk = sev[core.SEV_HIGH] + sev[core.SEV_CRITICAL];

  return (
    <div className="flex flex-col gap-4">
      <div className="grid grid-cols-2 gap-4 xl:grid-cols-4">
        <KpiCard title="Alerts raised" value={s.alerts.length} subtitle={s.alerts.length === 0 ? "No detection run yet" : `${core.alertHeapSize()} open · ${s.alerts.length - core.alertHeapSize()} closed`} accent="#38bdf8" />
        <KpiCard title="Duplicates suppressed" value={s.suppressedAlertCount} subtitle={`within ${s.duplicateInterval} minute(s) · same rule + IP`} accent="#a78bfa" />
        <KpiCard title="High-risk alerts" value={highRisk} subtitle={`${sev[core.SEV_CRITICAL]} Critical · ${sev[core.SEV_HIGH]} High · ${sev[core.SEV_MEDIUM]} Medium`} accent="#fb7185" />
        <KpiCard title="Open in priority queue" value={core.alertHeapSize()} subtitle={`${s.alerts.length} total alerts in memory`} accent="#fbbf24" />
      </div>

      <div className="grid gap-4 xl:grid-cols-[1fr_380px]">
        <div className="flex min-w-0 flex-col gap-4">
          <Card>
            <CardHeader className="flex flex-wrap items-center gap-2">
              <CardTitle className="mr-auto">Detection rules</CardTitle>
              <Button variant="outline" size="sm"
                onClick={() => {
                  let changed = 0;
                  for (const r of s.rules) if (r.enabled) changed++;
                  toast(`Rule settings applied (${changed} enabled). Run detection to evaluate them.`);
                }}>
                Apply rule changes
              </Button>
              <Button variant="outline" size="sm"
                title="Add a benign admin-pc → db-server SQL maintenance scenario and re-run detection; R4 flags it so you can investigate and mark it False Positive"
                onClick={() => {
                  const ok = act(() => {
                    if (!core.addFalsePositiveScenario()) return false;
                    core.initDetection();
                    core.runDetection();
                    return true;
                  });
                  if (!ok) {
                    toast("Generate events first (Events → Generate 1,200 events), then run the false-positive demo.");
                    return;
                  }
                  toast("False-positive demo: added routine admin-pc → db-server sql maintenance events (Day 7 09:00) and re-ran detection. An R4 High alert for 10.0.1.5 appears — investigate it, deduce it's authorized maintenance, then click 'Mark FP'.");
                }}>
                False-positive demo
              </Button>
              <Button variant="destructive" size="sm"
                onClick={() => { act(() => core.initDetection()); toast("Default rules, indicators and analyst ring restored; alerts cleared."); }}>
                Restore defaults
              </Button>
            </CardHeader>
            <CardContent className="space-y-2">
              {s.rules.map((rule) => (
                <div key={rule.id} className="flex flex-wrap items-center gap-3 rounded-lg border border-border/60 bg-muted/40 px-3 py-2">
                  <input type="checkbox" className="size-4 accent-sky-500" checked={rule.enabled} onChange={(e) => act(() => { rule.enabled = e.target.checked; })} />
                  <div className="min-w-[200px] flex-1">
                    <div className="text-xs font-semibold text-foreground">{rule.name}</div>
                    <div className="text-[10px] text-muted-foreground">{rule.description}</div>
                  </div>
                  <Badge variant="outline" className={severityBg[rule.severity]}>{core.severityName(rule.severity)}</Badge>
                  {rule.threshold > 0 ? (
                    <div className="flex items-center gap-1 text-[10px] text-muted-foreground">
                      <Input type="number" min={1} max={core.MAX_EVENTS} value={rule.threshold} onChange={(e) => act(() => { rule.threshold = Number(e.target.value); })} className="h-7 w-16 px-2 text-xs" />
                      events in
                      <Input type="number" min={1} max={core.MINUTES_PER_WEEK} value={rule.window} onChange={(e) => act(() => { rule.window = Number(e.target.value); })} className="h-7 w-20 px-2 text-xs" />
                      min
                    </div>
                  ) : (
                    <span className="text-[10px] italic text-muted-foreground">single-event trigger</span>
                  )}
                </div>
              ))}
            </CardContent>
          </Card>

          <Card>
            <CardHeader className="flex items-center justify-between">
              <CardTitle>Last detection run</CardTitle>
              <span className="text-[11px] font-semibold text-sky-300">
                {s.alerts.length === 0 ? "No detection run yet" : `${s.alerts.length} alerts created · ${s.suppressedAlertCount} duplicates suppressed`}
              </span>
            </CardHeader>
            <CardContent className="grid gap-4 md:grid-cols-2">
              <BarChart labels={["Low", "Medium", "High", "Critical"]}
                values={[sev[core.SEV_LOW], sev[core.SEV_MEDIUM], sev[core.SEV_HIGH], sev[core.SEV_CRITICAL]]}
                color="bg-amber-400" />
              <table className="text-xs">
                <thead className="text-left text-muted-foreground"><tr><th className="py-1">Rule</th><th className="text-right">Alerts</th></tr></thead>
                <tbody>
                  {s.rules.map((rule, r) => (
                    <tr key={rule.id} className="border-t border-border/40">
                      <td className="py-1.5">{rule.name}</td>
                      <td className={`text-right font-mono ${ruleCounts[r] > 0 ? "" : "text-muted-foreground"}`}>{ruleCounts[r]}</td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </CardContent>
          </Card>
        </div>

        <div className="flex flex-col gap-4">
          <Card>
            <CardHeader><CardTitle>Suspicious indicators</CardTitle></CardHeader>
            <CardContent className="space-y-2">
              <p className="font-mono text-[11px] text-sky-200">suspiciousTrie · {core.trieKeyCount(s.suspiciousTrie)} keys · {core.trieNodeCount(s.suspiciousTrie)} nodes</p>
              <ul className="max-h-[150px] min-h-[90px] overflow-auto rounded-lg border border-border/60 bg-muted/40 p-1 font-mono text-xs">
                {s.suspiciousList.map((ind) => (
                  <li key={ind} className="flex items-center justify-between rounded px-2 py-1 hover:bg-muted/50">
                    <span>{ind}</span>
                    <button className="text-[10px] text-rose-300 hover:underline" onClick={() => { act(() => core.removeSuspiciousIndicator(ind)); toast("Indicator removed and trie pruned."); }}>remove</button>
                  </li>
                ))}
                {s.suspiciousList.length === 0 && <li className="px-2 py-4 text-center text-muted-foreground">No indicators.</li>}
              </ul>
              <div className="flex gap-2">
                <Input value={indicator} onChange={(e) => setIndicator(e.target.value)} onKeyDown={(e) => {
                  if (e.key !== "Enter") return;
                  const pos = core.addSuspiciousIndicator(indicator.trim());
                  toast(pos >= 0 ? "Indicator added to the suspicious trie." : "Could not add indicator (duplicate, invalid character, or list full).");
                  if (pos >= 0) setIndicator("");
                }} placeholder="IP or prefix, e.g. 10.9.9.9" />
                <Button variant="outline" onClick={() => {
                  const pos = core.addSuspiciousIndicator(indicator.trim());
                  toast(pos >= 0 ? "Indicator added to the suspicious trie." : "Could not add indicator (duplicate, invalid character, or list full).");
                  if (pos >= 0) setIndicator("");
                }}>Add</Button>
              </div>
              <p className="text-[10px] text-muted-foreground">Allowed characters: digits, '.' and ':'. A stored prefix such as 198.51.100. matches every IP that begins with it.</p>
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Duplicate suppression</CardTitle></CardHeader>
            <CardContent className="space-y-2">
              <p className="text-[11px] text-muted-foreground">Alerts from the same rule and same source IP within this interval are counted as suppressed instead of created. 0 suppresses only same-minute duplicates.</p>
              <div className="flex items-center gap-2 text-xs">
                <span>Interval</span>
                <span className="flex-1" />
                <Input type="number" min={0} max={core.MINUTES_PER_DAY} value={s.duplicateInterval} onChange={(e) => act(() => { s.duplicateInterval = Number(e.target.value); })} className="h-7 w-28" />
                <span className="text-muted-foreground">minutes</span>
              </div>
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Rule cheat sheet</CardTitle></CardHeader>
            <CardContent className="space-y-0.5 font-mono text-[11px] text-muted-foreground">
              <div>R1 source IP matches indicator/prefix → High</div>
              <div>R2 failed logins ≥ threshold in window → High</div>
              <div>R3 connections ≥ threshold in window → Critical</div>
              <div>R4 telnet / rdp / sql service access → High</div>
              <div>R5 ws-* → db-server with sql → Medium</div>
              <div>R6 any events ≥ threshold in window → Low</div>
              <div className="pt-2">
                <Button size="sm" className="w-full" onClick={() => { detect(); toast("Detection run finished."); }}>Run detection now</Button>
              </div>
            </CardContent>
          </Card>
        </div>
      </div>
    </div>
  );
}
