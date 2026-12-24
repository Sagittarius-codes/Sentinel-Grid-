import { useEffect, useMemo, useState } from "react";
import {
  ChevronLeft,
  ChevronRight,
  Gauge,
  Pause,
  Play,
  RotateCcw,
  SkipForward,
  Workflow,
} from "lucide-react";
import { StepView } from "@/components/StepView";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { scenarioById, scenarios } from "@/lib/dryrun";
import { cn } from "@/lib/utils";

const SPEEDS = [
  { label: "0.5×", ms: 1200 },
  { label: "1×", ms: 650 },
  { label: "2×", ms: 320 },
];

export function DryRunPage({ initialScenarioId }: { initialScenarioId?: string } = {}) {
  const [scenarioId, setScenarioId] = useState(
    initialScenarioId && scenarios.some((s) => s.id === initialScenarioId) ? initialScenarioId : scenarios[0].id
  );
  const [index, setIndex] = useState(0);
  const [playing, setPlaying] = useState(false);
  const [speed, setSpeed] = useState(SPEEDS[1].ms);

  const scenario = scenarioById(scenarioId);
  const steps = useMemo(() => scenario.build(), [scenario]);
  const last = steps.length - 1;
  const step = steps[Math.min(index, last)];

  // Fixed-speed auto run: one timeout per step, cleaned up on pause/unmount.
  useEffect(() => {
    if (!playing) return;
    if (index >= last) {
      setPlaying(false);
      return;
    }
    const timer = setTimeout(() => setIndex((i) => Math.min(i + 1, last)), speed);
    return () => clearTimeout(timer);
  }, [playing, index, last, speed]);

  const selectScenario = (id: string) => {
    setScenarioId(id);
    setIndex(0);
    setPlaying(false);
  };

  return (
    <div className="flex flex-col gap-4">
      <div className="grid gap-4 lg:grid-cols-[250px_minmax(0,1fr)]">
        <Card className="h-fit">
          <CardHeader>
            <CardTitle className="flex items-center gap-2">
              <Workflow className="size-4 text-neon" /> Structure library
            </CardTitle>
            <span className="font-mono text-[10px] text-muted-foreground">{scenarios.length} modules</span>
          </CardHeader>
          <CardContent className="flex flex-col gap-1">
            {scenarios.map((s) => (
              <button
                key={s.id}
                onClick={() => selectScenario(s.id)}
                className={cn(
                  "w-full rounded-lg border px-2.5 py-2 text-left transition-all duration-200",
                  scenarioId === s.id
                    ? "border-neon/40 bg-neon-dim"
                    : "border-transparent hover:border-border hover:bg-muted/50"
                )}
              >
                <div className={cn("text-sm font-medium", scenarioId === s.id && "text-neon")}>{s.name}</div>
                <div className="mt-0.5 truncate font-mono text-[10px] text-muted-foreground">{s.structure}</div>
              </button>
            ))}
          </CardContent>
        </Card>

        <div className="flex min-w-0 flex-col gap-4">
          <Card>
            <CardHeader className="flex-wrap">
              <div>
                <CardTitle className="flex items-center gap-2 text-base">
                  <Gauge className="size-4 text-neon" /> {scenario.name}
                </CardTitle>
                <p className="mt-1 max-w-xl text-xs text-muted-foreground">{scenario.blurb}</p>
              </div>
              <div className="flex items-center gap-2 font-mono text-[10px] text-muted-foreground">
                <span className="rounded border border-border px-1.5 py-0.5">{scenario.structure}</span>
                <span className="rounded border border-neon/40 bg-neon-dim px-1.5 py-0.5 text-neon">{scenario.complexity}</span>
              </div>
            </CardHeader>
            <CardContent className="flex flex-col gap-3">
              <div className="flex items-center gap-3">
                <div className="h-1.5 flex-1 overflow-hidden rounded-full bg-muted">
                  <div
                    className="h-full rounded-full bg-neon transition-all duration-300"
                    style={{ width: `${last === 0 ? 100 : ((index + 1) / steps.length) * 100}%` }}
                  />
                </div>
                <span className="shrink-0 font-mono text-[10px] text-muted-foreground tabular-nums">
                  {index + 1} / {steps.length}
                </span>
              </div>

              <div className="flex flex-wrap items-center gap-1.5">
                <Button
                  size="sm"
                  className="glow-ring"
                  onClick={() => setPlaying((p) => !p)}
                  disabled={index >= last && !playing}
                >
                  {playing ? <Pause className="size-4" /> : <Play className="size-4" />}
                  {playing ? "Pause" : index >= last ? "Finished" : "Auto run"}
                </Button>
                <Button variant="outline" size="sm" onClick={() => setIndex((i) => Math.max(0, i - 1))} disabled={index === 0}>
                  <ChevronLeft className="size-4" /> Step back
                </Button>
                <Button variant="outline" size="sm" onClick={() => setIndex((i) => Math.min(last, i + 1))} disabled={index >= last}>
                  Step <ChevronRight className="size-4" />
                </Button>
                <Button variant="outline" size="sm" onClick={() => { setIndex(0); setPlaying(false); }}>
                  <RotateCcw className="size-4" /> Reset
                </Button>
                <Button variant="ghost" size="sm" onClick={() => setIndex(last)} disabled={index >= last}>
                  <SkipForward className="size-4" /> End
                </Button>
                <div className="ml-auto flex items-center gap-1 rounded-lg border border-border p-0.5">
                  {SPEEDS.map((s) => (
                    <button
                      key={s.ms}
                      onClick={() => setSpeed(s.ms)}
                      className={cn(
                        "rounded px-2 py-1 font-mono text-[10px] transition-colors",
                        speed === s.ms ? "bg-neon-dim text-neon" : "text-muted-foreground hover:text-foreground"
                      )}
                    >
                      {s.label}
                    </button>
                  ))}
                </div>
              </div>

              <div className="rounded-xl border border-border/70 bg-background/40 p-3 sm:p-4">
                <div className="mb-3 flex items-start justify-between gap-3 border-b border-border/60 pb-2">
                  <div>
                    <div className="font-mono text-[10px] tracking-[0.16em] text-neon uppercase">step {index + 1}</div>
                    <div className="mt-0.5 text-sm font-semibold">{step.title}</div>
                    <p className="mt-1 max-w-2xl text-xs leading-relaxed text-muted-foreground">{step.detail}</p>
                  </div>
                  {playing && (
                    <span className="mt-1 flex items-center gap-1 font-mono text-[10px] text-neon">
                      <span className="size-1.5 animate-blink rounded-full bg-neon" /> RUNNING
                    </span>
                  )}
                </div>
                <StepView step={step} />
              </div>
            </CardContent>
          </Card>

          <div className="grid gap-4 md:grid-cols-2">
            <Card>
              <CardHeader>
                <CardTitle className="text-sm">How it works</CardTitle>
              </CardHeader>
              <CardContent className="flex flex-col gap-2 text-xs leading-relaxed text-muted-foreground">
                <p className="text-sm font-medium text-foreground">{scenario.name}</p>
                <p>{scenario.concept}</p>
                <span className="w-fit rounded-md border border-border bg-muted/60 px-2 py-0.5 font-mono text-[11px]">
                  {scenario.complexity}
                </span>
              </CardContent>
            </Card>
            <Card>
              <CardHeader>
                <CardTitle className="text-sm">Step log</CardTitle>
                <span className="font-mono text-[10px] text-muted-foreground">click to jump</span>
              </CardHeader>
              <CardContent className="max-h-56 overflow-y-auto p-2">
                {steps.map((s, i) => (
                  <button
                    key={i}
                    onClick={() => { setIndex(i); setPlaying(false); }}
                    className={cn(
                      "flex w-full items-center gap-2 rounded px-2 py-1 text-left font-mono text-[11px] transition-colors",
                      i === index ? "bg-neon-dim text-neon" : "text-muted-foreground hover:bg-muted/60 hover:text-foreground"
                    )}
                  >
                    <span className="w-6 shrink-0 tabular-nums opacity-60">{String(i + 1).padStart(2, "0")}</span>
                    <span className="truncate">{s.title}</span>
                  </button>
                ))}
              </CardContent>
            </Card>
          </div>
        </div>
      </div>
    </div>
  );
}
