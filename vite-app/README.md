# Sentinel Grid Web GUI

The Phase 2 front end: a Vite + React 19 + TypeScript single-page app styled with Tailwind CSS 4
and shadcn/ui. It runs a TypeScript port of the Phase 1 C++ simulation entirely in the browser,
so no server or native build is needed.

All data is simulated in memory with the seed `20261223u`; nothing contacts a real network.

## Stack

| Layer | Choice |
|---|---|
| Build | Vite 8 |
| UI | React 19 + TypeScript |
| Styling | Tailwind CSS 4 + shadcn/ui (`base-nova` style, Base UI primitives) |
| Icons | lucide-react |
| Simulation | `src/sim/core.ts` (TS port of the C++ core) + `src/sim/store.ts` (subscription/actions) |

## Run

```bash
npm install        # already installed in this workspace
npm run dev        # http://localhost:5173
npm run build      # production bundle in dist/
npm run preview    # serve the built bundle
npm run typecheck  # tsc --noEmit
```

## Demo script

For a presentation-ready walkthrough with exact clicks and expected numbers across all nine pages,
see [`../docs/DEMO_SCRIPT.md`](../docs/DEMO_SCRIPT.md).

## Where things live

```
src/
  sim/
    core.ts        constants, seeded RNG, topology, generator, hash, AVL, trie,
                   queue, heaps, sorts, searches, analyst ring, history stack,
                   detection rules, alert workflow, analytics, reports, persistence
    store.ts       version-based subscription store + pipeline actions (act/notify)
  hooks/
    use-sim.ts     useSyncExternalStore hook that re-renders pages after actions
  pages/           Dashboard, Topology, Events, Detection, Alerts, Investigation,
                   Analytics, Dry run, System
  lib/
    dryrun/        recorded-step dry runs (AVL, trie, hash, heap, queue, stack,
                   BFS, merge/quick/insertion sort)
  components/      KpiCard, BarChart, StepView, ThemeControls, Toast + shadcn/ui
  lib/             shared labels, colours and `cn`
```

## Themes

Two neon accents - **blue** ("batman tech") and **green** ("matrix") - combined with dark and
light modes. Switch them from the header (or press `d` for light/dark). The choice persists in
`localStorage` and is applied before first paint.

## Dry runs

The **Dry run** page replays any recorded data-structure operation. Each step is a snapshot plus
a plain-language explanation. Use **Step** / **Step back** for a manual dry run, or **Auto run**
at 0.5x / 1x / 2x for a fixed-speed playback; the step log lets you jump anywhere.

## Notes

- The C++ core in the repository root remains the graded console artifact; this app mirrors its
  behaviour (same 1,200 events, 34 alerts and 201 suppressed duplicates on the default seed).
- All state is in memory. The System page downloads the six persistence files bundled as
  `sentinel-grid-state.json` and can load that bundle back; reports download as plain text.
- The world is preloaded on first render (topology + detection defaults, 1,200 events, queue
  processing, detection) exactly like the console demo's opening steps.
