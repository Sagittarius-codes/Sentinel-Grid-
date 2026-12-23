// Presentation helpers shared by the pages.
import * as core from "@/sim/core";

export { formatSimTime as formatTime } from "@/sim/core";

export const severityColor: Record<number, string> = {
  [core.SEV_LOW]: "text-emerald-400",
  [core.SEV_MEDIUM]: "text-amber-400",
  [core.SEV_HIGH]: "text-orange-400",
  [core.SEV_CRITICAL]: "text-rose-400",
};

export const severityBg: Record<number, string> = {
  [core.SEV_LOW]: "bg-emerald-500/10 border-emerald-500/30 text-emerald-300",
  [core.SEV_MEDIUM]: "bg-amber-500/10 border-amber-500/30 text-amber-300",
  [core.SEV_HIGH]: "bg-orange-500/10 border-orange-500/30 text-orange-300",
  [core.SEV_CRITICAL]: "bg-rose-500/10 border-rose-500/30 text-rose-300",
};

export const statusBg: Record<number, string> = {
  [core.ALERT_OPEN]: "bg-rose-500/10 border-rose-500/30 text-rose-300",
  [core.ALERT_INVESTIGATING]: "bg-sky-500/10 border-sky-500/30 text-sky-300",
  [core.ALERT_RESOLVED]: "bg-emerald-500/10 border-emerald-500/30 text-emerald-300",
  [core.ALERT_FALSE_POSITIVE]: "bg-slate-500/10 border-slate-500/30 text-slate-300",
};

export const severityText: Record<number, string> = {
  [core.SEV_LOW]: "Low",
  [core.SEV_MEDIUM]: "Medium",
  [core.SEV_HIGH]: "High",
  [core.SEV_CRITICAL]: "Critical",
};

export function percent(part: number, total: number): string {
  if (total <= 0) return "0.0%";
  return `${((100 * part) / total).toFixed(1)}%`;
}
