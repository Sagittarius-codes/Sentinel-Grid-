interface BarChartProps {
  labels: string[];
  values: number[];
  color?: string;
  height?: number;
  showValues?: boolean;
}

/** Lightweight CSS bar chart (no charting dependency). */
export function BarChart({ labels, values, color = "bg-sky-400", height = 150, showValues = true }: BarChartProps) {
  const max = Math.max(1, ...values);
  // Reserve room for the value and label lines; bars get explicit pixel
  // heights (percentage heights would not resolve inside a flex column).
  const plot = Math.max(20, height - 30);
  return (
    <div className="flex items-stretch gap-1" style={{ height }}>
      {values.map((value, i) => (
        <div key={`${labels[i]}-${i}`} className="flex min-w-0 flex-1 flex-col items-center justify-end gap-0.5">
          <div className="flex w-full flex-1 flex-col items-center justify-end">
            {showValues && value > 0 && <span className="text-[9px] leading-none text-muted-foreground tabular-nums">{value}</span>}
            <div
              className={`w-full rounded-t ${color}`}
              style={{ height: Math.max(value > 0 ? 2 : 0, (value / max) * plot) }}
              title={`${labels[i]}: ${value}`}
            />
          </div>
          <span className="w-full truncate text-center text-[9px] text-muted-foreground">{labels[i]}</span>
        </div>
      ))}
    </div>
  );
}
