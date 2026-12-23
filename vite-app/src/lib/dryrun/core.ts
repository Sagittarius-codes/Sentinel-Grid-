import type { BucketView, Mark, Scenario, Step, TreeNodeSnap } from "./types"

// =================================================================== HASH TABLE
function hashSteps(): Step[] {
  const size = 7
  const buckets: string[][] = Array.from({ length: size }, () => [])
  const steps: Step[] = []
  const hash = (key: string): number => {
    let h = 0
    for (const ch of key) h = (h * 31 + ch.charCodeAt(0)) % size
    return h
  }
  const view = (): BucketView[] => buckets.map((chain, i) => ({ key: String(i), items: [...chain] }))
  const push = (title: string, detail: string, activeBucket?: number) => {
    steps.push({ title, detail, buckets: view(), activeBucket })
  }

  push("Empty hash table", `${size} buckets, each holding a chain for collisions (separate chaining).`)
  const insert = (key: string) => {
    const b = hash(key)
    push(
      `Hash "${key}" -> bucket ${b}`,
      `h("${key}") = (h * 31 + charCode) mod ${size} = ${b}. Collisions are expected and handled by chaining.`,
      b
    )
    buckets[b].push(key)
    push(
      `Insert "${key}"`,
      buckets[b].length > 1
        ? `Bucket ${b} already held ${buckets[b].length - 1} key(s), so "${key}" is appended to the chain.`
        : `Bucket ${b} was empty, so it now holds a single-node chain.`,
      b
    )
  }

  const search = (key: string) => {
    const b = hash(key)
    push(`Search "${key}" -> bucket ${b}`, `Recompute the hash: ${b}. Only that chain needs to be scanned.`, b)
    const chain = buckets[b]
    if (!chain.length) {
      push(`Search "${key}" - miss`, `Bucket ${b} is empty, so the key is absent.`, b)
      return
    }
    for (let i = 0; i < chain.length; i++) {
      push(
        `Compare with chain node ${i}`,
        `"${chain[i]}" ${chain[i] === key ? "matches" : "does not match"} "${key}".`,
        b
      )
      if (chain[i] === key) {
        push(`Search "${key}" - hit`, `Found after ${i + 1} comparison(s) instead of scanning every key.`, b)
        return
      }
    }
    push(`Search "${key}" - miss`, "Walked the whole chain without a match.", b)
  }

  for (const key of ["10.0.1.10", "203.0.113.66", "10.0.2.20", "198.51.100.23", "192.0.2.77"]) insert(key)
  search("10.0.2.20")
  search("172.16.0.9")
  push("Average cost", "With a good hash function each chain stays short, so lookup is O(1) on average and O(n) worst case.")
  return steps
}

// =================================================================== MIN HEAP
function heapSteps(): Step[] {
  const heap: number[] = []
  const steps: Step[] = []

  const treeView = (): TreeNodeSnap[] => {
    const out: TreeNodeSnap[] = []
    let order = 0
    const walk = (i: number, parent: string | undefined, depth: number) => {
      if (i >= heap.length) return
      const id = `i${i}`
      walk(2 * i + 1, id, depth + 1)
      out.push({ id, label: String(heap[i]), parent, order: order++, depth })
      walk(2 * i + 2, id, depth + 1)
    }
    walk(0, undefined, 0)
    return out
  }

  const push = (title: string, detail: string, marks: Record<number, Mark> = {}, activeTree: string[] = []) => {
    steps.push({
      title,
      detail,
      array: { items: heap.map(String), marks },
      tree: treeView(),
      activeTree,
    })
  }

  push("Empty min-heap", "A complete binary tree stored in an array: children of i are 2i+1 and 2i+2.")
  const insert = (value: number) => {
    heap.push(value)
    let i = heap.length - 1
    push(`Insert ${value}`, `Append at index ${i} (keeps the tree complete), then bubble up.`, { [i]: "active" }, [`i${i}`])
    while (i > 0) {
      const p = Math.floor((i - 1) / 2)
      push(`Compare ${heap[i]} with parent ${heap[p]}`, heap[i] < heap[p] ? "Child is smaller - swap." : "Heap property holds - stop.", { [i]: "compare", [p]: "compare" }, [`i${i}`, `i${p}`])
      if (heap[i] >= heap[p]) break
      ;[heap[i], heap[p]] = [heap[p], heap[i]]
      push("Swap up", `${heap[p]} moved down to index ${i}, ${heap[i]} moved up to ${p}.`, { [i]: "swap", [p]: "swap" }, [`i${i}`, `i${p}`])
      i = p
    }
  }

  const extractMin = () => {
    const min = heap[0]
    push(`Extract min (${min})`, `The root is always the minimum. Move the last leaf to the root, then bubble down.`, { 0: "active" }, ["i0"])
    const last = heap.pop() as number
    if (!heap.length) {
      push("Heap empty", `Removed ${min}; nothing left.`)
      return
    }
    heap[0] = last
    push(`Move ${last} to root`, "This keeps the array compact but may violate the heap property.", { 0: "swap" }, ["i0"])
    let i = 0
    while (true) {
      const l = 2 * i + 1
      const r = 2 * i + 2
      let smallest = i
      if (l < heap.length && heap[l] < heap[smallest]) smallest = l
      if (r < heap.length && heap[r] < heap[smallest]) smallest = r
      const marks: Record<number, Mark> = { [i]: "compare" }
      if (l < heap.length) marks[l] = "compare"
      if (r < heap.length) marks[r] = "compare"
      push(`Compare children of index ${i}`, `Smallest among parent ${heap[i]}${l < heap.length ? `, left ${heap[l]}` : ""}${r < heap.length ? `, right ${heap[r]}` : ""} is ${heap[smallest]}.`, marks, [`i${i}`])
      if (smallest === i) break
      ;[heap[i], heap[smallest]] = [heap[smallest], heap[i]]
      push("Swap down", "The smaller child becomes the parent.", { [i]: "swap", [smallest]: "swap" }, [`i${i}`, `i${smallest}`])
      i = smallest
    }
  }

  for (const v of [42, 17, 8, 25, 3, 11]) insert(v)
  extractMin()
  extractMin()
  push("Result", "Every operation keeps the min at index 0. Insert and extract are O(log n); peek is O(1).")
  return steps
}

// =================================================================== QUEUES
function queueSteps(): Step[] {
  const steps: Step[] = []
  const fifo: string[] = []
  const pushFifo = (title: string, detail: string) =>
    steps.push({ title, detail, queue: { items: [...fifo], front: 0 } })

  pushFifo("FIFO queue", "Enqueue at the rear, dequeue from the front - first in, first out.")
  for (const item of ["event-101", "event-102", "event-103"]) {
    fifo.push(item)
    pushFifo(`Enqueue ${item}`, `Added at the rear. Front is still ${fifo[0]}.`)
  }
  fifo.shift()
  pushFifo("Dequeue", "Removed event-101 from the front; event-102 is now first.")

  // Circular queue with fixed capacity
  const capacity = 5
  const slots: string[] = Array.from({ length: capacity }, () => "")
  let front = 0
  let count = 0
  const pushCirc = (title: string, detail: string) =>
    steps.push({
      title,
      detail,
      queue: { items: [...slots], front, capacity, circular: true },
    })
  pushCirc("Circular queue", `Fixed ${capacity} slots with a front index and a count. Rear = (front + count) % ${capacity}.`)
  const enqueue = (item: string) => {
    if (count === capacity) {
      pushCirc(`Enqueue ${item} - full`, "The queue is full; reject or overwrite depending on policy.")
      return
    }
    const rear = (front + count) % capacity
    slots[rear] = item
    count++
    pushCirc(`Enqueue ${item}`, `Wrote to slot ${rear} = (front ${front} + count ${count - 1}) % ${capacity}.`)
  }
  const dequeue = () => {
    if (!count) {
      pushCirc("Dequeue - empty", "Nothing to remove.")
      return
    }
    const item = slots[front]
    slots[front] = ""
    front = (front + 1) % capacity
    count--
    pushCirc(`Dequeue ${item}`, `Removed from slot ${(front - 1 + capacity) % capacity}; front wraps to ${front}.`)
  }
  for (const item of ["A", "B", "C", "D", "E"]) enqueue(item)
  dequeue()
  dequeue()
  enqueue("F")
  enqueue("G")
  pushCirc("Wrap-around", "The rear wrapped past the end and reused slot indices freed at the front - no shifting needed.")
  return steps
}

// =================================================================== STACK
function stackSteps(): Step[] {
  const stack: string[] = []
  const steps: Step[] = []
  const pushStep = (title: string, detail: string, active?: number) => {
    steps.push({
      title,
      detail,
      stack: [...stack],
      array: active === undefined ? undefined : { items: [...stack], marks: { [active]: "active" } },
    })
  }
  pushStep("Empty stack", "A linked stack only touches the top - push and pop are O(1).")
  for (const item of ["alert-1", "alert-2", "alert-3"]) {
    stack.push(item)
    pushStep(`Push ${item}`, `New top is ${item}.`, stack.length - 1)
  }
  stack.pop()
  pushStep("Pop", "Removed the top (alert-3) - last in, first out. This is how the undo history works.")
  stack.push("alert-4")
  pushStep("Push alert-4", "Undo would now reverse alert-4 first.")
  pushStep("Bottom is untouched", "Only the top is accessible, which keeps undo ordering exact.")
  return steps
}

// =================================================================== GRAPH BFS
function graphSteps(): Step[] {
  const nodes = [
    { id: "A", label: "A", x: 12, y: 18 },
    { id: "B", label: "B", x: 42, y: 10 },
    { id: "C", label: "C", x: 45, y: 40 },
    { id: "D", label: "D", x: 72, y: 20 },
    { id: "E", label: "E", x: 74, y: 48 },
    { id: "F", label: "F", x: 12, y: 45 },
  ]
  const edges = [
    { a: "A", b: "B" },
    { a: "A", b: "F" },
    { a: "B", b: "C" },
    { a: "B", b: "D" },
    { a: "C", b: "E" },
    { a: "D", b: "E" },
    { a: "F", b: "C" },
  ]
  const adj: Record<string, string[]> = {}
  for (const n of nodes) adj[n.id] = []
  for (const e of edges) {
    adj[e.a].push(e.b)
    adj[e.b].push(e.a)
  }
  const steps: Step[] = []
  const visited: string[] = []
  const queue: string[] = ["A"]
  const vis = new Set<string>()
  vis.add("A")
  const push = (title: string, detail: string, active: string) => {
    steps.push({
      title,
      detail,
      graph: { nodes, edges, active: [active], visited: [...visited], path: [...queue] },
      queue: { items: [...queue], front: 0 },
    })
  }
  steps.push({
    title: "Start BFS at A",
    detail: "BFS explores level by level using a FIFO queue. A is enqueued and marked visited up front to avoid duplicates.",
    graph: { nodes, edges, active: ["A"], visited: [], path: ["A"] },
    queue: { items: ["A"], front: 0 },
  })
  while (queue.length) {
    const cur = queue.shift() as string
    visited.push(cur)
    push(`Dequeue ${cur}`, `Visit ${cur}, then enqueue every unvisited neighbor.`, cur)
    for (const nb of adj[cur]) {
      if (!vis.has(nb)) {
        vis.add(nb)
        queue.push(nb)
        push(`Discover ${nb}`, `${nb} is adjacent to ${cur} and unvisited: mark visited and enqueue.`, cur)
      }
    }
  }
  steps.push({
    title: "BFS complete",
    detail: `Visit order: ${visited.join(" -> ")}. Unreachable nodes would simply never enter the queue.`,
    graph: { nodes, edges, visited: [...visited] },
  })
  return steps
}

export const coreScenarios: Scenario[] = [
  {
    id: "hash-table",
    name: "Hash table",
    structure: "Separate chaining",
    complexity: "O(1) average · O(n) worst",
    blurb: "Compute bucket indices, insert IPs and resolve collisions by chaining.",
    concept: "Looks up all events for an IP without scanning the full event log.",
    build: hashSteps,
  },
  {
    id: "min-heap",
    name: "Min-heap / priority queue",
    structure: "Complete binary tree in an array",
    complexity: "O(log n) insert/extract · O(1) peek",
    blurb: "Insert values, bubble up, then extract the minimum and bubble down.",
    concept: "Serves the most severe open alert first in the alert workflow.",
    build: heapSteps,
  },
  {
    id: "queue",
    name: "Queue (FIFO + circular)",
    structure: "Linear + ring buffer",
    complexity: "O(1) enqueue/dequeue",
    blurb: "Enqueue and dequeue events, then wrap a fixed-size circular queue.",
    concept: "Incoming events wait in FIFO order; analysts are assigned round-robin.",
    build: queueSteps,
  },
  {
    id: "stack",
    name: "Stack",
    structure: "LIFO",
    complexity: "O(1) push/pop",
    blurb: "Push and pop alert actions to see LIFO ordering.",
    concept: "Backs the undoable investigation history.",
    build: stackSteps,
  },
  {
    id: "graph-bfs",
    name: "Graph BFS",
    structure: "Adjacency list",
    complexity: "O(V + E)",
    blurb: "Traverse a network graph level by level from a starting node.",
    concept: "Finds connected devices and reachability in the network topology.",
    build: graphSteps,
  },
]
