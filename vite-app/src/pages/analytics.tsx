import { useMemo, useState } from "react";
import * as core from "@/sim/core";
import { useSim } from "@/hooks/use-sim";
import { useToast } from "@/components/toast";
import { KpiCard } from "@/components/kpi-card";
import { BarChart } from "@/components/bar-chart";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { percent } from "@/lib/labels";

function downloadText(name: string, text: string) {
  const blob = new Blob([text], { type: "text/plain" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = name;
  a.click();
  URL.revokeObjectURL(url);
}

export function AnalyticsPage() {
  useSim();
  const toast = useToast();
  const s = core.state;
  const [day, setDay] = useState(1);

  const sev = core.alertSeverityCounts();
  const highRisk = sev[core.SEV_HIGH] + sev[core.SEV_CRITICAL];
  const avg = core.averageResolutionMinutes();
  const hourly = useMemo(() => core.hourlyActivity(), [s.events]);
  const daily = useMemo(() => {
    const out: number[] = [];
    for (let d = 1; d <= 7; d++) {
      const start = (d - 1) * core.MINUTES_PER_DAY;
      const end = start + core.MINUTES_PER_DAY - 1;
      out.push(s.events.filter((e) => e.time >= start && e.time <= end).length);
    }
    return out;
  }, [s.events]);
  const ruleCounts = core.alertRuleCounts();
  const topIps = useMemo(() => core.topAlertIps(10), [s.hashTable, s.alerts]);
  const topTotal = topIps.reduce((acc, t) => acc + t.score, 0);
  const volumes = useMemo(() => core.rankDeviceVolumes(), [s.devices, s.events]);
  const volumeTotal = volumes.reduce((acc, v) => acc + v.score, 0);
  const statusCounts = [0, 0, 0, 0];
  for (const a of s.alerts) statusCounts[a.status]++;

  const writeDaily = () => {
    const text = core.buildDailyReport(day);
    if (!text) { toast("Invalid day."); return; }
    downloadText(core.dailyReportFileName(day), text);
    toast(`Daily report for Day ${day} downloaded.`);
  };
  const writeWeekly = () => {
    downloadText(core.WEEKLY_REPORT_FILE, core.buildWeeklyReport());
    toast("Weekly report downloaded.");
  };

  return (
    <div className="flex flex-col gap-4">
      <Card>
        <CardContent className="flex flex-wrap items-center gap-2 py-3">
          <span className="text-sm font-semibold">Reports</span>
          <span className="text-[11px] text-muted-foreground">Plain-text summaries downloaded to your machine:</span>
          <span className="flex-1" />
          <select className="rounded-md border border-border bg-background px-2 py-1.5 text-xs" value={day} onChange={(e) => setDay(Number(e.target.value))}>
            {[1, 2, 3, 4, 5, 6, 7].map((d) => <option key={d} value={d}>Day {d}</option>)}
          </select>
          <Button variant="outline" size="sm" onClick={writeDaily}>Write daily report</Button>
          <Button size="sm" onClick={writeWeekly}>Write weekly report</Button>
        </CardContent>
      </Card>

      <div className="grid grid-cols-2 gap-4 xl:grid-cols-4">
        <KpiCard title="Total events" value={s.events.length}
          subtitle={s.events.length === 0 ? "No events generated yet" : `${s.devices.length} devices · ${core.avlNodeCount()} timestamps · ${Math.floor((s.events[s.events.length - 1]?.time ?? 0) / 60)}-hour span`} accent="#38bdf8" />
        <KpiCard title="Total alerts" value={s.alerts.length}
          subtitle={s.alerts.length === 0 ? "No detection run yet" : `${s.suppressedAlertCount} suppressed as duplicates`} accent="#fbbf24" />
        <KpiCard title="High-risk alerts" value={highRisk}
          subtitle={`${sev[core.SEV_CRITICAL]} Critical · ${sev[core.SEV_HIGH]} High · ${sev[core.SEV_MEDIUM]} Medium · ${sev[core.SEV_LOW]} Low`} accent="#fb7185" />
        <KpiCard title="Avg resolution" value={avg < 0 ? "—" : `${avg} min`}
          subtitle={avg < 0 ? "No closed alerts yet" : `simulated clock ${s.simNow} min`} accent="#34d399" />
      </div>

      <div className="grid gap-4 xl:grid-cols-5">
        <Card className="xl:col-span-2">
          <CardHeader><CardTitle>Hourly activity</CardTitle></CardHeader>
          <CardContent><BarChart labels={Array.from({ length: 24 }, (_, h) => String(h))} values={hourly} /></CardContent>
        </Card>
        <Card className="xl:col-span-2">
          <CardHeader><CardTitle>Events per simulated day</CardTitle></CardHeader>
          <CardContent><BarChart labels={[1, 2, 3, 4, 5, 6, 7].map((d) => `D${d}`)} values={daily} color="bg-cyan-400" /></CardContent>
        </Card>
        <Card>
          <CardHeader><CardTitle>Alerts by rule</CardTitle></CardHeader>
          <CardContent><BarChart labels={[1, 2, 3, 4, 5, 6].map((r) => `R${r}`)} values={ruleCounts} color="bg-amber-400" /></CardContent>
        </Card>
      </div>

      <div className="grid gap-4 xl:grid-cols-2">
        <Card>
          <CardHeader className="flex items-center justify-between">
            <CardTitle>Top alert-generating IPs</CardTitle>
            <span className="text-[11px] text-muted-foreground">max heap</span>
          </CardHeader>
          <CardContent>
            <table className="w-full text-xs">
              <thead className="text-left text-muted-foreground"><tr><th className="py-1">Rank</th><th>Source IP</th><th className="text-right">Alerts</th><th className="text-right">Share</th></tr></thead>
              <tbody>
                {topIps.map((t, i) => (
                  <tr key={t.name} className="border-t border-border/40">
                    <td className="py-1.5 font-mono">#{i + 1}</td>
                    <td className="font-mono">{t.name}</td>
                    <td className="text-right font-mono">{t.score}</td>
                    <td className="text-right font-mono">{percent(t.score, topTotal)}</td>
                  </tr>
                ))}
                {topIps.length === 0 && <tr><td colSpan={4} className="py-6 text-center text-muted-foreground">No alerts yet — run detection first.</td></tr>}
              </tbody>
            </table>
          </CardContent>
        </Card>

        <Card>
          <CardHeader className="flex items-center justify-between">
            <CardTitle>Device event volume</CardTitle>
            <span className="text-[11px] text-muted-foreground">
              {s.alerts.length === 0 ? "No alerts yet" : `${statusCounts[0]} Open · ${statusCounts[1]} Investigating · ${statusCounts[2]} Resolved · ${statusCounts[3]} False Positive`}
            </span>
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
                    <td className="text-right font-mono">{percent(v.score, volumeTotal)}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </CardContent>
        </Card>
      </div>
    </div>
  );
}
