import { useState } from "react";
import * as core from "@/sim/core";
import { detect, generate, processQueue, runFullDemo } from "@/sim/store";
import { useSim } from "@/hooks/use-sim";
import { useToast } from "@/components/toast";
import { ThemeControls } from "@/components/theme-controls";
import { Button } from "@/components/ui/button";
import { DashboardPage } from "@/pages/dashboard";
import { TopologyPage } from "@/pages/topology";
import { EventsPage } from "@/pages/events";
import { DetectionPage } from "@/pages/detection";
import { AlertsPage } from "@/pages/alerts";
import { InvestigationPage } from "@/pages/investigation";
import { AnalyticsPage } from "@/pages/analytics";
import { DryRunPage } from "@/pages/dryrun";
import { LiveStructuresPage } from "@/pages/livestructures";
import { SystemPage } from "@/pages/system";

interface PageProps {
  openDryRun?: (scenarioId: string) => void;
  initialScenarioId?: string;
}

interface PageDef {
  key: string;
  label: string;
  title: string;
  subtitle: string;
  component: (props: PageProps) => React.JSX.Element;
}

const PAGES: PageDef[] = [
  { key: "dashboard", label: "Dashboard", title: "Security operations overview", subtitle: "Live snapshot of the simulated network, alert queue and data-structure health", component: DashboardPage },
  { key: "topology", label: "Topology", title: "Network topology", subtitle: "Module 1 · adjacency list, BFS, DFS, Dijkstra and Prim on the seeded 16-device network", component: TopologyPage },
  { key: "events", label: "Events", title: "Event stream", subtitle: "Module 2 · 1,200 simulated events, FIFO queue, hash indexing, AVL time index and trie", component: EventsPage },
  { key: "detection", label: "Detection", title: "Detection rules", subtitle: "Module 3 · six transparent rules, suspicious-indicator trie and duplicate suppression", component: DetectionPage },
  { key: "alerts", label: "Alerts", title: "Alert queue & workflow", subtitle: "Module 4 · min-heap priority queue, analyst ring, status updates, undo and history stack", component: AlertsPage },
  { key: "investigation", label: "Investigation", title: "Investigation", subtitle: "Module 5 · hash lookups, trie prefix search, adjacency neighbours, shortest paths, timeline & reports", component: InvestigationPage },
  { key: "analytics", label: "Analytics", title: "Analytics & reports", subtitle: "Module 6 · charts, rankings, hourly/daily aggregates and text reports", component: AnalyticsPage },
  { key: "dryrun", label: "Dry run", title: "Data structure dry runs", subtitle: "Step-by-step or auto-run visualisations: AVL, trie, hash, heap, queue, stack, BFS and sorts", component: DryRunPage },
  { key: "live", label: "Live structures", title: "Live data structures", subtitle: "Every structure rendered from current memory: adjacency list, event array, queue, hash, AVL, tries, heap, ring, stack", component: LiveStructuresPage },
  { key: "system", label: "System", title: "System & persistence", subtitle: "Save/load state bundles, reset state and live runtime diagnostics", component: SystemPage },
];

// The world is initialised once before the first render, then the demo
// pipeline is preloaded (topology + detection defaults, 1,200 events, queue
// processing and a detection run) exactly like the Qt app's startup.
if (core.state.rules.length === 0) {
  core.initTopology();
  core.initDetection();
}
if (core.state.events.length === 0) {
  core.generateEvents(1200);
  core.processEventQueue();
  core.runDetection();
}

export default function App() {
  useSim();
  const toast = useToast();
  const [pageIndex, setPageIndex] = useState(0);
  const [initialDryRunScenario, setInitialDryRunScenario] = useState<string | undefined>(undefined);
  const page = PAGES[pageIndex];
  const PageComponent = page.component;
  const s = core.state;

  const openDryRun = (scenarioId: string) => {
    setInitialDryRunScenario(scenarioId);
    const idx = PAGES.findIndex((p) => p.key === "dryrun");
    if (idx >= 0) setPageIndex(idx);
  };

  return (
    <div className="scanlines flex h-svh overflow-hidden bg-background text-foreground">
      <aside className="flex w-[224px] shrink-0 flex-col border-r border-border/60 bg-sidebar px-4 py-5">
        <div className="flex items-center gap-2.5">
          <img src="/sentinel-grid-logo-blue.jpg" alt="Sentinel Grid" className="sg-logo-blue size-10 shrink-0 rounded-xl object-cover ring-1 ring-neon/30" />
          <img src="/sentinel-grid-logo-green.jpg" alt="Sentinel Grid" className="sg-logo-green size-10 shrink-0 rounded-xl object-cover ring-1 ring-neon/30" />
          <div>
            <div className="text-[17px] leading-tight font-extrabold tracking-tight text-foreground">Sentinel Grid</div>
            <div className="text-[10px] font-semibold text-muted-foreground">IDS SIMULATOR · WEB</div>
          </div>
        </div>

        <div className="mt-7 mb-2 pl-1.5 text-[10px] font-bold tracking-[1px] text-muted-foreground">WORKSPACE</div>
        <nav className="flex flex-col gap-1">
          {PAGES.map((p, i) => (
            <button key={p.key} onClick={() => setPageIndex(i)}
              className={`rounded-lg border px-3 py-2 text-left text-[13px] transition-colors ${i === pageIndex
                ? "border-neon/40 bg-neon-dim font-semibold text-neon"
                : "border-transparent text-muted-foreground hover:bg-muted/60 hover:text-foreground"}`}>
              {String(i + 1).padStart(2, "0")}&nbsp;&nbsp;{p.label}
              {p.key === "alerts" && s.alerts.length > 0 && (
                <span className="ml-1 text-[10px] text-amber-400">· {core.alertHeapSize()}</span>
              )}
            </button>
          ))}
        </nav>

        <div className="flex-1" />
        <Button variant="outline" size="sm" className="mb-4" onClick={() => toast(runFullDemo())}>▶ Run full demo</Button>
        <div className="text-[10px] leading-relaxed text-muted-foreground">
          Simulated data only<br />Seed 20261223u · 1,200 events<br />Core C++17 + TypeScript port · React 19
        </div>
      </aside>

      <main className="flex min-w-0 flex-1 flex-col">
        <header className="flex flex-wrap items-center gap-2 border-b border-border/60 px-5 py-3">
          <div className="min-w-0 flex-1">
            <h1 className="truncate text-2xl font-bold tracking-tight text-foreground">{page.title}</h1>
            <p className="truncate text-[13px] text-muted-foreground">{page.subtitle}</p>
          </div>
          <ThemeControls />
          <span className="rounded-lg border border-border/60 bg-muted/50 px-2.5 py-1.5 font-mono text-[11px] text-neon">
            sim {s.simNow} min · {core.alertHeapSize()} open in PQ
          </span>
          <Button variant="outline" size="sm" onClick={() => { generate(); toast("Generated 1,200 deterministic events into the FIFO queue."); }}>Generate 1,200</Button>
          <Button variant="outline" size="sm" onClick={() => { processQueue(); toast("Queue processed into hash table, AVL time index and trie."); }}>Process queue</Button>
          <Button size="sm" onClick={() => { detect(); toast("Detection finished: priority queue rebuilt."); }}>Run detection</Button>
        </header>

        <div className="min-h-0 flex-1 overflow-y-auto p-5">
          <PageComponent openDryRun={openDryRun} initialScenarioId={initialDryRunScenario} />
        </div>
      </main>
    </div>
  );
}
