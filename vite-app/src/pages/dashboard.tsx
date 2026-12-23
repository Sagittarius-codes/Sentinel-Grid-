import * as core from "@/sim/core";
import { generate, detect, processQueue } from "@/sim/store";
import { useSim } from "@/hooks/use-sim";
import { useToast } from "@/components/toast";
import { KpiCard } from "@/components/kpi-card";
import { BarChart } from "@/components/bar-chart";
import { Badge } from "@/components/ui/badge";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { severityBg, statusBg, formatTime } from "@/lib/labels";

export function DashboardPage() {
  useSim();
  const toast = useToast();
  const s = core.state;

  const sev = core.alertSeverityCounts();
  const highRisk = sev[core.SEV_HIGH] + sev[core.SEV_CRITICAL];
  const avg = core.averageResolutionMinutes();
  const hourly = core.hourlyActivity();
  const topAlerts = core.sortedAlertsBySeverity()
    .map((i) => s.alerts[i])
    .filter((a) => a.severity >= core.SEV_HIGH)
    .slice(0, 7);

  const links = core.undirectedLinkCount();
  const activeLinks = (() => {
    let n = 0;
    for (let i = 0; i < s.devices.length; i++)
      for (let e = s.devices[i].head; e; e = e.next) if (i < e.to && e.active) n++;
    return n;
  })();
  const closed = s.alerts.filter(
    (a) => (a.status === core.ALERT_RESOLVED || a.status === core.ALERT_FALSE_POSITIVE) && a.resolvedTime >= 0,
  ).length;

  return (
    <div className="flex flex-col gap-4">
      <div className="grid grid-cols-2 gap-4 xl:grid-cols-4">
        <KpiCard
          title="Events indexed"
          value={s.events.length}
          subtitle={s.events.length === 0 ? "No events generated yet" : `${core.avlNodeCount()} distinct timestamps · ${core.queueSize()} queued`}
          accent="#38bdf8"
        />
        <KpiCard
          title="Open alerts in queue"
          value={core.alertHeapSize()}
          subtitle={s.alerts.length === 0 ? "No alerts raised yet" : `${s.alerts.length} alerts total · ${s.suppressedAlertCount} suppressed`}
          accent="#fbbf24"
        />
        <KpiCard
          title="High-risk alerts"
          value={highRisk}
          subtitle={`${sev[core.SEV_CRITICAL]} Critical · ${sev[core.SEV_HIGH]} High · ${sev[core.SEV_MEDIUM]} Medium`}
          accent="#fb7185"
        />
        <KpiCard
          title="Avg resolution"
          value={avg < 0 ? "—" : `${avg} min`}
          subtitle={avg < 0 ? "No closed alerts yet" : `${closed} closed · ${s.simNow} simulated analyst min`}
          accent="#34d399"
        />
      </div>

      <div className="grid gap-4 xl:grid-cols-5">
        <Card className="xl:col-span-3">
          <CardHeader><CardTitle>Hourly network activity</CardTitle></CardHeader>
          <CardContent>
            <BarChart labels={Array.from({ length: 24 }, (_, h) => String(h))} values={hourly} />
          </CardContent>
        </Card>
        <Card className="xl:col-span-2">
          <CardHeader><CardTitle>Alert severity mix</CardTitle></CardHeader>
          <CardContent>
            <BarChart
              labels={["Low", "Medium", "High", "Critical"]}
              values={[sev[core.SEV_LOW], sev[core.SEV_MEDIUM], sev[core.SEV_HIGH], sev[core.SEV_CRITICAL]]}
              color="bg-amber-400"
            />
            <div className="mt-3 flex flex-wrap gap-3 text-[11px] text-muted-foreground">
              <span className="text-emerald-400">● Low {sev[core.SEV_LOW]}</span>
              <span className="text-amber-400">● Medium {sev[core.SEV_MEDIUM]}</span>
              <span className="text-orange-400">● High {sev[core.SEV_HIGH]}</span>
              <span className="text-rose-400">● Critical {sev[core.SEV_CRITICAL]}</span>
            </div>
          </CardContent>
        </Card>
      </div>

      <div className="grid gap-4 xl:grid-cols-5">
        <Card className="xl:col-span-3">
          <CardHeader><CardTitle>High-priority alerts</CardTitle></CardHeader>
          <CardContent>
            {topAlerts.length === 0 ? (
              <p className="py-6 text-center text-sm text-muted-foreground">No alerts yet — run detection to populate the queue.</p>
            ) : (
              <table className="w-full text-xs">
                <thead>
                  <tr className="text-left text-muted-foreground">
                    <th className="py-1 pr-2">#</th><th className="py-1 pr-2">Severity</th><th className="py-1 pr-2">Rule</th>
                    <th className="py-1 pr-2">Source IP</th><th className="py-1 pr-2">Event time</th><th className="py-1">Status</th>
                  </tr>
                </thead>
                <tbody>
                  {topAlerts.map((a) => (
                    <tr key={a.id} className="border-t border-border/50">
                      <td className="py-1.5 pr-2 font-mono">#{a.id}</td>
                      <td className="py-1.5 pr-2"><Badge variant="outline" className={severityBg[a.severity]}>{core.severityName(a.severity)}</Badge></td>
                      <td className="py-1.5 pr-2">{core.state.rules[a.ruleId - 1]?.name ?? "Unknown rule"}</td>
                      <td className="py-1.5 pr-2 font-mono">{a.srcIp}</td>
                      <td className="py-1.5 pr-2 font-mono">{formatTime(a.time)}</td>
                      <td className="py-1.5"><Badge variant="outline" className={statusBg[a.status]}>{core.alertStatusName(a.status)}</Badge></td>
                    </tr>
                  ))}
                </tbody>
              </table>
            )}
          </CardContent>
        </Card>

        <Card className="xl:col-span-2">
          <CardHeader><CardTitle>Operational state</CardTitle></CardHeader>
          <CardContent className="space-y-2 text-xs">
            {[
              ["Devices online", `${core.onlineDeviceCount()} / ${s.devices.length} online`],
              ["Active links", `${activeLinks} / ${links} active`],
              ["Incoming FIFO queue", s.events.length === 0 ? "empty" : core.queueSize() > 0 ? `${core.queueSize()} pending` : "drained (0 pending)"],
              ["Hash table", s.events.length === 0 ? "empty" : `${s.hashEntryCount} IPs · ${core.hashUsedBuckets()} buckets`],
              ["AVL time index", s.events.length === 0 ? "empty" : `${core.avlNodeCount()} nodes · h ${core.avlHeight(s.avlRoot)}`],
              ["Observed-IP trie", s.events.length === 0 ? "empty" : `${core.trieKeyCount(s.ipTrie)} keys · ${core.trieNodeCount(s.ipTrie)} nodes`],
              ["Duplicates suppressed", `${s.suppressedAlertCount} alerts`],
            ].map(([k, v]) => (
              <div key={k} className="flex items-center justify-between gap-3">
                <span className="text-muted-foreground">{k}</span>
                <span className="text-right font-medium">{v}</span>
              </div>
            ))}
            <div className="flex gap-2 pt-2">
              <Button variant="outline" size="sm" onClick={() => { generate(); toast("Generated 1,200 events into the FIFO queue."); }}>Generate 1,200</Button>
              <Button variant="outline" size="sm" onClick={() => { processQueue(); toast("Queue processed into hash, AVL and trie."); }}>Process Queue</Button>
              <Button size="sm" className="flex-1" onClick={() => { detect(); toast("Detection run finished."); }}>Run Detection</Button>
            </div>
          </CardContent>
        </Card>
      </div>
    </div>
  );
}
