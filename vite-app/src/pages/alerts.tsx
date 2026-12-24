import { useMemo, useState } from "react";
import * as core from "@/sim/core";
import { act } from "@/sim/store";
import { useSim } from "@/hooks/use-sim";
import { useToast } from "@/components/toast";
import { Badge } from "@/components/ui/badge";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { Dialog, DialogContent, DialogHeader, DialogTitle } from "@/components/ui/dialog";
import { severityBg, statusBg, formatTime } from "@/lib/labels";

export function AlertsPage() {
  useSim();
  const toast = useToast();
  const s = core.state;

  const [statusFilter, setStatusFilter] = useState(-1);
  const [sevFilter, setSevFilter] = useState(0);
  const [prioritySort, setPrioritySort] = useState(true);
  const [selectedId, setSelectedId] = useState(-1);
  const [escalationsOpen, setEscalationsOpen] = useState(false);

  const rows = useMemo(() => {
    const order = prioritySort ? core.sortedAlertsBySeverity() : s.alerts.map((_, i) => i);
    return order.filter((i) => (statusFilter < 0 || s.alerts[i].status === statusFilter) && (sevFilter < 1 || s.alerts[i].severity === sevFilter));
  }, [s.alerts, statusFilter, sevFilter, prioritySort]);

  const selectedIdx = selectedId > 0 ? core.alertIndexById(selectedId) : (rows.length ? rows[0] : -1);
  const selected = selectedIdx >= 0 ? s.alerts[selectedIdx] : null;

  const statusCounts = [0, 0, 0, 0];
  for (const a of s.alerts) statusCounts[a.status]++;
  const unresolved = s.alerts.filter((a) => a.status === core.ALERT_OPEN || a.status === core.ALERT_INVESTIGATING);
  const escalations = unresolved.filter((a) => a.severity >= core.SEV_HIGH);

  const changeStatus = (status: number) => {
    if (selectedIdx < 0) { toast("Select an alert first."); return; }
    const a = s.alerts[selectedIdx];
    if (!act(() => core.updateAlertStatus(selectedIdx, status))) {
      toast(a.status === status ? `Alert #${a.id} is already ${core.alertStatusName(status)}.` : "Status was not changed.");
      return;
    }
    const updated = s.alerts[selectedIdx];
    toast(status === core.ALERT_RESOLVED || status === core.ALERT_FALSE_POSITIVE
      ? `Alert #${updated.id} is now ${core.alertStatusName(status)} at simulated minute ${updated.resolvedTime}.`
      : `Alert #${updated.id} is now ${core.alertStatusName(status)}${status === core.ALERT_INVESTIGATING ? ` — analyst ${s.analysts[updated.analyst] ?? "unassigned"}` : ""}.`);
  };

  const markFalsePositive = (alertIndex: number) => {
    const a = s.alerts[alertIndex];
    if (a.status === core.ALERT_FALSE_POSITIVE) return;
    if (!act(() => core.updateAlertStatus(alertIndex, core.ALERT_FALSE_POSITIVE))) {
      toast(`Could not mark alert #${a.id} as False Positive.`);
      return;
    }
    setSelectedId(a.id);
    toast(`Alert #${a.id} marked False Positive — closed and removed from the open priority queue.`);
  };

  const history = useMemo(() => {
    const out: core.HistoryNode[] = [];
    for (let h = s.historyTop; h; h = h.next) out.push(h);
    return out;
  }, [s.historyTop, s.historyCount]);

  return (
    <div className="flex flex-col gap-4">
      <Card>
        <CardContent className="flex flex-wrap items-center gap-2 py-3">
          <span className="text-sm font-semibold">Priority queue</span>
          <span className="text-[11px] text-muted-foreground">
            {s.alerts.length === 0 ? "No alerts yet — run detection first."
              : `${s.alerts.length} alerts · ${core.alertHeapSize()} open in PQ · ${statusCounts[core.ALERT_INVESTIGATING]} investigating · ${statusCounts[core.ALERT_RESOLVED] + statusCounts[core.ALERT_FALSE_POSITIVE]} closed (${statusCounts[core.ALERT_FALSE_POSITIVE]} false positive) · simulated clock ${s.simNow} min`}
          </span>
          <span className="flex-1" />
          <Button variant="outline" size="sm" onClick={() => {
            const idx = core.alertHeapPeek();
            if (idx < 0) { toast("Priority queue is empty."); return; }
            setSelectedId(s.alerts[idx].id);
            setStatusFilter(-1); setSevFilter(0);
            toast(`Next priority alert: #${s.alerts[idx].id} [${core.severityName(s.alerts[idx].severity)}] ${s.rules[s.alerts[idx].ruleId - 1]?.name} from ${s.alerts[idx].srcIp}`);
          }}>Peek Next</Button>
          <Button size="sm" onClick={() => {
            if (s.alerts.length === 0) { toast("No alerts. Run detection first."); return; }
            const idx = act(() => core.processNextAlert());
            if (idx < 0) { toast("No Open alerts in the priority queue."); return; }
            setSelectedId(s.alerts[idx].id);
            toast(`Alert #${s.alerts[idx].id} assigned to ${s.analysts[s.alerts[idx].analyst] ?? "analyst"} · Investigating. PQ holds ${core.alertHeapSize()} open alert(s).`);
          }}>Process Next Alert</Button>
          <Button variant="outline" size="sm" onClick={() => toast(act(() => core.undoLastAlertAction()) ? "Last alert action undone (status, analyst and resolved time restored)." : "Nothing to undo (history stack is empty).")}>Undo Last</Button>
        </CardContent>
      </Card>

      <div className="grid gap-4 xl:grid-cols-[1fr_370px]">
        <div className="flex min-w-0 flex-col gap-4">
          <Card className="min-w-0">
            <CardHeader className="flex flex-wrap items-center gap-2">
              <CardTitle className="mr-1">Alerts</CardTitle>
              <select className="rounded-md border border-border bg-background px-2 py-1 text-xs" value={statusFilter} onChange={(e) => setStatusFilter(Number(e.target.value))}>
                <option value={-1}>Any status</option>
                {[0, 1, 2, 3].map((st) => <option key={st} value={st}>{core.alertStatusName(st)}</option>)}
              </select>
              <select className="rounded-md border border-border bg-background px-2 py-1 text-xs" value={sevFilter} onChange={(e) => setSevFilter(Number(e.target.value))}>
                <option value={0}>Any severity</option>
                {[1, 2, 3, 4].map((sv) => <option key={sv} value={sv}>{core.severityName(sv)}</option>)}
              </select>
              <label className="flex items-center gap-1.5 text-xs text-muted-foreground">
                <input type="checkbox" className="size-3.5 accent-sky-500" checked={prioritySort} onChange={(e) => setPrioritySort(e.target.checked)} />
                Priority order
              </label>
            </CardHeader>
            <CardContent>
              <div className="max-h-[430px] overflow-auto rounded-lg border border-border/60">
                <table className="w-full text-[11px]">
                  <thead className="sticky top-0 bg-card text-left text-muted-foreground">
                    <tr><th className="px-2 py-1.5">#</th><th>Severity</th><th>Rule</th><th>Source IP</th><th>Event #</th><th>Event time</th><th>Status</th><th>Analyst</th><th className="px-2 text-right">Quick action</th></tr>
                  </thead>
                  <tbody>
                    {rows.map((i) => {
                      const a = s.alerts[i];
                      return (
                        <tr key={i} onClick={() => setSelectedId(a.id)} className={`cursor-pointer border-t border-border/40 ${selected?.id === a.id ? "bg-sky-500/10" : "hover:bg-muted/40"}`}>
                          <td className="px-2 py-1 font-mono">#{a.id}</td>
                          <td><Badge variant="outline" className={severityBg[a.severity]}>{core.severityName(a.severity)}</Badge></td>
                          <td>{s.rules[a.ruleId - 1]?.name}</td>
                          <td className="font-mono">{a.srcIp}</td>
                          <td className="font-mono">{a.eventId}</td>
                          <td className="font-mono">{formatTime(a.time)}</td>
                          <td><Badge variant="outline" className={statusBg[a.status]}>{core.alertStatusName(a.status)}</Badge></td>
                          <td>{a.analyst < 0 ? "Unassigned" : s.analysts[a.analyst]}</td>
                          <td className="px-2 text-right">
                            <Button variant="ghost" size="sm" className="h-6 px-2 text-[10px] text-rose-300"
                              disabled={a.status === core.ALERT_FALSE_POSITIVE}
                              title="Mark this alert as a False Positive without selecting it first"
                              onClick={(e) => { e.stopPropagation(); markFalsePositive(i); }}>
                              {a.status === core.ALERT_FALSE_POSITIVE ? "FP ✓" : "Mark FP"}
                            </Button>
                          </td>
                        </tr>
                      );
                    })}
                    {rows.length === 0 && <tr><td colSpan={9} className="px-3 py-6 text-center text-muted-foreground">No alerts match the filters.</td></tr>}
                  </tbody>
                </table>
              </div>
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Investigation history stack ({s.historyCount} entries, top first)</CardTitle></CardHeader>
            <CardContent>
              <ul className="max-h-[130px] overflow-auto font-mono text-[10px]">
                {history.map((h, i) => (
                  <li key={i} className="border-t border-border/40 py-1 first:border-t-0">
                    [{i}] {h.action} | alert #{h.alertId} | {core.alertStatusName(h.oldStatus)} → {core.alertStatusName(h.newStatus)} | analyst {h.oldAnalyst < 0 ? "Unassigned" : s.analysts[h.oldAnalyst]} → {h.newAnalyst < 0 ? "Unassigned" : s.analysts[h.newAnalyst]}
                    {h.oldResolvedTime !== h.newResolvedTime ? ` | resolvedTime ${h.oldResolvedTime} → ${h.newResolvedTime}` : ""} | t={h.time} min
                  </li>
                ))}
                {history.length === 0 && <li className="py-2 text-muted-foreground">(empty) — process an alert or update a status to push an entry.</li>}
              </ul>
            </CardContent>
          </Card>
        </div>

        <div className="flex flex-col gap-4">
          <Card>
            <CardHeader className="flex items-center gap-2">
              <CardTitle className="mr-auto">{selected ? `Alert #${selected.id}` : "Alert"}</CardTitle>
              {selected && <Badge variant="outline" className={severityBg[selected.severity]}>{core.severityName(selected.severity).toUpperCase()}</Badge>}
              {selected && <Badge variant="outline" className={statusBg[selected.status]}>{core.alertStatusName(selected.status)}</Badge>}
            </CardHeader>
            <CardContent className="space-y-2 text-xs">
              {selected ? (
                <>
                  <div className="font-medium text-foreground">{s.rules[selected.ruleId - 1]?.name}</div>
                  <div className="grid grid-cols-2 gap-x-3 gap-y-2">
                    {[
                      ["Source IP", selected.srcIp], ["Event", `#${selected.eventId}`],
                      ["Event time", formatTime(selected.time)], ["Assigned analyst", selected.analyst < 0 ? "Unassigned" : s.analysts[selected.analyst]],
                    ].map(([k, v]) => (
                      <div key={k}>
                        <div className="text-[9px] font-semibold tracking-wide text-muted-foreground uppercase">{k}</div>
                        <div className="font-mono text-[11px]">{v}</div>
                      </div>
                    ))}
                    <div className="col-span-2">
                      <div className="text-[9px] font-semibold tracking-wide text-muted-foreground uppercase">Simulated clock</div>
                      <div className="text-[11px]">{selected.resolvedTime >= 0 ? `Raised at ${selected.raisedTime} · closed at ${selected.resolvedTime} simulated minutes` : `Raised at ${selected.raisedTime} simulated minutes · not closed yet`}</div>
                    </div>
                  </div>
                </>
              ) : (
                <p className="py-4 text-muted-foreground">Process the priority queue or select an alert to inspect it.</p>
              )}
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Update selected alert</CardTitle></CardHeader>
            <CardContent className="space-y-2">
              <div className="grid grid-cols-2 gap-2">
                <Button variant="outline" size="sm" disabled={!selected} onClick={() => changeStatus(core.ALERT_INVESTIGATING)}>Set Investigating</Button>
                <Button size="sm" disabled={!selected} onClick={() => changeStatus(core.ALERT_RESOLVED)}>Resolve</Button>
                <Button variant="outline" size="sm" disabled={!selected} onClick={() => changeStatus(core.ALERT_FALSE_POSITIVE)}>False Positive</Button>
                <Button variant="outline" size="sm" disabled={!selected} onClick={() => changeStatus(core.ALERT_OPEN)}>Reopen (Open)</Button>
              </div>
              <p className="text-[10px] text-muted-foreground">Closing an alert advances the simulated analyst clock by 15 minutes and stores resolvedTime. Every accepted update pushes a history entry.</p>
            </CardContent>
          </Card>

          <Card>
            <CardHeader><CardTitle>Escalation watch</CardTitle></CardHeader>
            <CardContent className="space-y-2">
              <p className="text-[11px] text-muted-foreground">
                {unresolved.length === 0 ? "No unresolved alerts — everything is closed."
                  : `${unresolved.length} unresolved alert(s) · ${escalations.length} escalation notification(s) for unresolved High/Critical alerts`}
              </p>
              <Button variant="outline" size="sm" className="w-full" onClick={() => setEscalationsOpen(true)}>View escalation notifications</Button>
            </CardContent>
          </Card>
        </div>
      </div>

      <Dialog open={escalationsOpen} onOpenChange={setEscalationsOpen}>
        <DialogContent className="max-w-2xl">
          <DialogHeader><DialogTitle>Unresolved alerts & escalation notifications</DialogTitle></DialogHeader>
          <p className="text-xs text-muted-foreground">
            {unresolved.length === 0 ? "There are no unresolved alerts."
              : `${unresolved.length} unresolved alert(s); ${escalations.length} High/Critical alert(s) trigger escalation notifications.`}
          </p>
          <pre className="max-h-[360px] overflow-auto rounded-lg border border-border/60 bg-background/60 p-3 font-mono text-[11px] whitespace-pre-wrap text-muted-foreground">
{unresolved.length === 0 ? "All alerts are Resolved or marked False Positive." : unresolved.map((a) => {
  const high = a.severity === core.SEV_HIGH || a.severity === core.SEV_CRITICAL;
  return `${high ? ">>> ESCALATION NOTIFICATION: " : "Alert unresolved: "}alert #${a.id} [${core.severityName(a.severity)}] ${s.rules[a.ruleId - 1]?.name}` +
    (high ? ` is unresolved since ${formatTime(a.time)} (${core.alertStatusName(a.status)}, analyst ${a.analyst < 0 ? "Unassigned" : s.analysts[a.analyst]})` : ` — source ${a.srcIp}, status ${core.alertStatusName(a.status)}`);
}).join("\n")}
          </pre>
        </DialogContent>
      </Dialog>
    </div>
  );
}
