import type { ReactNode } from "react";
import { Card } from "@/components/ui/card";

interface KpiCardProps {
  title: string;
  value: ReactNode;
  subtitle?: ReactNode;
  accent?: string;
}

/** Compact metric card used across the dashboard and analytics pages. */
export function KpiCard({ title, value, subtitle, accent = "#38bdf8" }: KpiCardProps) {
  return (
    <Card className="gap-1 py-4">
      <div className="flex items-center justify-between px-4">
        <span className="text-[11px] font-semibold tracking-wide text-muted-foreground uppercase">{title}</span>
        <span className="text-[10px]" style={{ color: accent }}>●</span>
      </div>
      <div className="px-4 text-2xl font-bold tabular-nums">{value}</div>
      <div className="px-4 text-[11px] text-muted-foreground">{subtitle}</div>
    </Card>
  );
}
