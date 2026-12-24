import type { ReactNode } from "react"
import type { Mark, Step, TreeNodeSnap, TrieNodeSnap } from "@/lib/dryrun"
import { cn } from "@/lib/utils"

const markClass: Record<Mark, string> = {
  compare: "border-amber-500 bg-amber-500/15 text-amber-700 dark:text-amber-300",
  active: "border-neon bg-neon-soft text-neon",
  swap: "border-rose-500 bg-rose-500/15 text-rose-700 dark:text-rose-300",
  done: "border-emerald-500 bg-emerald-500/15 text-emerald-700 dark:text-emerald-300",
  muted: "border-border bg-muted/40 text-muted-foreground opacity-60",
}

function Section({ label, children }: { label: string; children: ReactNode }) {
  return (
    <div className="space-y-1.5">
      <div className="font-mono text-[10px] tracking-[0.16em] text-muted-foreground uppercase">{label}</div>
      {children}
    </div>
  )
}

function ArrayViz({ items, marks }: { items: string[]; marks?: Record<number, Mark> }) {
  const numeric = items.length > 0 && items.every((v) => v !== "" && Number.isFinite(Number(v)))
  if (numeric) {
    const max = Math.max(1, ...items.map(Number))
    return (
      <div className="flex min-h-32 items-end gap-1.5 overflow-x-auto pb-1">
        {items.map((item, i) => {
          const mark = marks?.[i]
          return (
            <div key={i} className="flex min-w-8 flex-1 flex-col items-center gap-1">
              <span className={cn("font-mono text-[10px] tabular-nums", mark ? "text-foreground" : "text-muted-foreground")}>{item}</span>
              <div
                className={cn(
                  "w-full rounded-t-sm border border-b-0 transition-all duration-300",
                  mark ? markClass[mark] : "border-border bg-muted"
                )}
                style={{ height: `${18 + (Number(item) / max) * 80}px` }}
              />
            </div>
          )
        })}
      </div>
    )
  }
  return (
    <div className="flex flex-wrap gap-1.5">
      {items.map((item, i) => {
        const mark = marks?.[i]
        return (
          <span key={i} className={cn("rounded-md border px-2 py-1 font-mono text-xs transition-colors", mark ? markClass[mark] : "border-border bg-muted/40")}>
            {item || "·"}
          </span>
        )
      })}
    </div>
  )
}

function BucketsViz({ buckets, active }: { buckets: Array<{ key: string; items: string[] }>; active?: number }) {
  return (
    <div className="space-y-1">
      {buckets.map((b, i) => (
        <div
          key={b.key}
          className={cn(
            "flex items-center gap-2 rounded-md border px-2 py-1 transition-all duration-300",
            i === active ? "border-neon bg-neon-dim" : "border-border/70"
          )}
        >
          <span className={cn("flex size-6 shrink-0 items-center justify-center rounded border font-mono text-[10px]", i === active ? "border-neon text-neon" : "border-border text-muted-foreground")}>
            {b.key}
          </span>
          <div className="flex flex-wrap items-center gap-1">
            {b.items.length === 0 && <span className="font-mono text-[10px] text-muted-foreground/60">empty</span>}
            {b.items.map((item, j) => (
              <span key={`${item}-${j}`} className="flex items-center gap-1">
                {j > 0 && <span className="text-muted-foreground/50">→</span>}
                <span className={cn("rounded border px-1.5 py-0.5 font-mono text-[11px]", i === active ? "border-neon/50 bg-neon-soft text-neon" : "border-border bg-muted/40")}>
                  {item}
                </span>
              </span>
            ))}
          </div>
        </div>
      ))}
    </div>
  )
}

function TreeViz({ nodes, active }: { nodes: TreeNodeSnap[]; active: string[] }) {
  if (!nodes.length) {
    return <div className="rounded-md border border-dashed border-border py-6 text-center font-mono text-xs text-muted-foreground">empty tree</div>
  }
  const gapX = 58
  const gapY = 62
  const padX = 30
  const padY = 26
  const maxOrder = Math.max(...nodes.map((n) => n.order))
  const maxDepth = Math.max(...nodes.map((n) => n.depth))
  const width = padX * 2 + maxOrder * gapX
  const height = padY * 2 + maxDepth * gapY
  const byId = new Map(nodes.map((n) => [n.id, n]))
  const xy = (n: TreeNodeSnap) => ({ x: padX + n.order * gapX, y: padY + n.depth * gapY })
  return (
    <div className="overflow-x-auto">
      <div className="relative mx-auto" style={{ width, height }}>
        <svg className="absolute inset-0" width={width} height={height} aria-hidden>
          {nodes.map((n) => {
            if (!n.parent) return null
            const p = byId.get(n.parent)
            if (!p) return null
            const a = xy(p)
            const b = xy(n)
            return <line key={n.id} x1={a.x} y1={a.y} x2={b.x} y2={b.y} className="stroke-border" strokeWidth={1.5} />
          })}
        </svg>
        {nodes.map((n) => {
          const { x, y } = xy(n)
          const isActive = active.includes(n.id)
          return (
            <div
              key={n.id}
              title={n.tip}
              className={cn(
                "absolute flex h-9 min-w-9 -translate-x-1/2 -translate-y-1/2 items-center justify-center rounded-full border px-1.5 font-mono text-xs transition-all duration-300",
                isActive
                  ? "border-neon bg-neon-soft text-neon shadow-[0_0_16px_var(--neon-soft)]"
                  : "border-border bg-card"
              )}
              style={{ left: x, top: y }}
            >
              {n.label}
            </div>
          )
        })}
      </div>
    </div>
  )
}

function TrieViz({ nodes, active }: { nodes: TrieNodeSnap[]; active: string[] }) {
  if (!nodes.length) {
    return <div className="rounded-md border border-dashed border-border py-6 text-center font-mono text-xs text-muted-foreground">empty trie</div>
  }
  // Tidy tree layout: leaves take sequential slots, each parent is centred over its children.
  const children = new Map<string | undefined, TrieNodeSnap[]>()
  for (const n of nodes) {
    const list = children.get(n.parent) ?? []
    list.push(n)
    children.set(n.parent, list)
  }
  const xs = new Map<string, number>()
  let leaf = 0
  const place = (n: TrieNodeSnap): number => {
    const kids = children.get(n.id) ?? []
    let x: number
    if (kids.length === 0) {
      x = leaf++
    } else {
      const childXs = kids.map(place)
      x = (childXs[0] + childXs[childXs.length - 1]) / 2
    }
    xs.set(n.id, x)
    return x
  }
  for (const n of nodes) if (!n.parent) place(n)

  const gapX = 60
  const gapY = 60
  const padX = 32
  const padY = 28
  const maxX = Math.max(...xs.values())
  const maxDepth = Math.max(...nodes.map((n) => n.depth))
  const width = padX * 2 + maxX * gapX
  const height = padY * 2 + maxDepth * gapY
  const xOf = (id: string) => padX + (xs.get(id) ?? 0) * gapX
  const yOf = (depth: number) => padY + depth * gapY
  const byId = new Map(nodes.map((n) => [n.id, n]))

  return (
    <div className="overflow-x-auto">
      <div className="relative mx-auto" style={{ width, height }}>
        <svg className="absolute inset-0" width={width} height={height} aria-hidden>
          {nodes.map((n) => {
            if (!n.parent) return null
            const p = byId.get(n.parent)
            if (!p) return null
            const lit = active.includes(n.id) && active.includes(p.id)
            return (
              <line
                key={n.id}
                x1={xOf(p.id)}
                y1={yOf(p.depth)}
                x2={xOf(n.id)}
                y2={yOf(n.depth)}
                className={lit ? "stroke-neon" : "stroke-border"}
                strokeWidth={1.5}
              />
            )
          })}
        </svg>
        {nodes.map((n) => {
          const isActive = active.includes(n.id)
          return (
            <div
              key={n.id}
              className={cn(
                "absolute flex h-8 min-w-8 -translate-x-1/2 -translate-y-1/2 items-center justify-center rounded-md border px-1.5 font-mono text-[11px] transition-all duration-300",
                isActive
                  ? "border-neon bg-neon-soft text-neon shadow-[0_0_16px_var(--neon-soft)]"
                  : "border-border bg-card",
                n.terminal && !isActive && "border-emerald-500/60",
                n.depth === 0 && "rounded-full px-2"
              )}
              style={{ left: xOf(n.id), top: yOf(n.depth) }}
            >
              {n.label}
              {n.terminal && <span className="absolute -top-1 -right-1 size-1.5 rounded-full bg-emerald-500" title="terminal node" />}
            </div>
          )
        })}
      </div>
    </div>
  )
}

function QueueViz({ items, front = 0, capacity, circular }: { items: string[]; front?: number; capacity?: number; circular?: boolean }) {
  if (circular) {
    const slots = capacity ? items.slice(0, capacity) : items
    return (
      <div className="flex flex-wrap gap-1.5">
        {slots.map((item, i) => (
          <div key={i} className="flex flex-col items-center gap-1">
            <div className={cn("flex h-8 min-w-14 items-center justify-center rounded-md border px-2 font-mono text-xs", i === front ? "border-neon bg-neon-soft text-neon" : item ? "border-border bg-muted/40" : "border-dashed border-border/60 text-muted-foreground/40")}>
              {item || "∅"}
            </div>
            <span className={cn("font-mono text-[9px]", i === front ? "text-neon" : "text-muted-foreground/60")}>
              {i === front ? "FRONT" : `[${i}]`}
            </span>
          </div>
        ))}
      </div>
    )
  }
  return (
    <div className="flex flex-wrap items-center gap-1.5">
      {items.length === 0 && <span className="font-mono text-xs text-muted-foreground">empty</span>}
      {items.map((item, i) => (
        <div key={`${item}-${i}`} className="flex items-center gap-1.5">
          {i > 0 && <span className="text-muted-foreground/40">←</span>}
          <span className={cn("rounded-md border px-2 py-1 font-mono text-xs", i === front ? "border-neon bg-neon-soft text-neon" : "border-border bg-muted/40")}>
            {item}
            {i === front && <span className="ml-1 text-[9px]">FRONT</span>}
          </span>
        </div>
      ))}
    </div>
  )
}

function StackViz({ items }: { items: string[] }) {
  return (
    <div className="flex flex-col items-start gap-1">
      {items.length === 0 && <span className="font-mono text-xs text-muted-foreground">empty</span>}
      {[...items].reverse().map((item, i) => (
        <div key={`${item}-${i}`} className={cn("flex min-w-32 items-center justify-between rounded-md border px-2 py-1 font-mono text-xs", i === 0 ? "border-neon bg-neon-soft text-neon" : "border-border bg-muted/30")}>
          <span>{item}</span>
          {i === 0 && <span className="text-[9px] tracking-wider">TOP</span>}
        </div>
      ))}
    </div>
  )
}

function GraphViz({
  nodes,
  edges,
  active = [],
  visited = [],
  path = [],
}: {
  nodes: Array<{ id: string; label: string; x: number; y: number }>
  edges: Array<{ a: string; b: string; weight?: number; active?: boolean }>
  active?: string[]
  visited?: string[]
  path?: string[]
}) {
  const pos = new Map(nodes.map((n) => [n.id, n]))
  const visitedSet = new Set(visited)
  const pathSet = new Set(path)
  const activeSet = new Set(active)
  return (
    <div className="rounded-md border border-border/60 bg-background/40 p-2">
      <svg viewBox="0 0 100 60" className="h-auto w-full" role="img" aria-label="Graph traversal">
        {edges.map((e, i) => {
          const a = pos.get(e.a)
          const b = pos.get(e.b)
          if (!a || !b) return null
          const hot = e.active || (visitedSet.has(e.a) && visitedSet.has(e.b)) || (pathSet.has(e.a) && pathSet.has(e.b))
          return <line key={i} x1={a.x} y1={a.y} x2={b.x} y2={b.y} className={hot ? "stroke-neon" : "stroke-border"} strokeWidth={hot ? 0.7 : 0.4} />
        })}
        {nodes.map((n) => {
          const isActive = activeSet.has(n.id)
          const isVisited = visitedSet.has(n.id)
          const inQueue = pathSet.has(n.id)
          return (
            <g key={n.id}>
              <circle
                cx={n.x}
                cy={n.y}
                r={5}
                strokeWidth={0.7}
                className={cn(
                  "transition-all duration-300",
                  isActive
                    ? "fill-neon stroke-neon"
                    : isVisited
                      ? "fill-emerald-500/20 stroke-emerald-500"
                      : inQueue
                        ? "fill-neon-soft stroke-neon"
                        : "fill-card stroke-border"
                )}
              />
              <text x={n.x} y={n.y + 1.2} textAnchor="middle" fontSize={3.4} className={cn("font-mono", isActive ? "fill-primary-foreground" : "fill-foreground")}>
                {n.label}
              </text>
            </g>
          )
        })}
      </svg>
    </div>
  )
}

export function StepView({ step }: { step: Step }) {
  return (
    <div className="space-y-3">
      {step.graph && <GraphViz {...step.graph} />}
      {step.queue && <Section label="Queue"><QueueViz {...step.queue} /></Section>}
      {step.array && <Section label="Array"><ArrayViz items={step.array.items} marks={step.array.marks} /></Section>}
      {step.stack && <Section label="Stack"><StackViz items={step.stack} /></Section>}
      {step.buckets && <Section label="Hash buckets"><BucketsViz buckets={step.buckets} active={step.activeBucket} /></Section>}
      {step.tree && <Section label="Tree"><TreeViz nodes={step.tree} active={step.activeTree ?? []} /></Section>}
      {step.trie && <Section label="Trie"><TrieViz nodes={step.trie} active={step.trieActive ?? []} /></Section>}
    </div>
  )
}
