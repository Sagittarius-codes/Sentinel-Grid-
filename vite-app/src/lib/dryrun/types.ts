export type Mark = "compare" | "active" | "done" | "swap" | "muted"

export interface ArrayView {
  items: string[]
  marks?: Record<number, Mark>
}

export interface BucketView {
  key: string
  items: string[]
}

export interface TreeNodeSnap {
  id: string
  label: string
  parent?: string
  order: number
  depth: number
  tip?: string
}

export interface TrieNodeSnap {
  id: string
  label: string
  depth: number
  parent?: string
  terminal?: boolean
}

export interface QueueView {
  items: string[]
  front?: number
  capacity?: number
  circular?: boolean
}

export interface GraphNodeSnap {
  id: string
  label: string
  x: number
  y: number
}

export interface GraphEdgeSnap {
  a: string
  b: string
  weight?: number
  active?: boolean
}

export interface GraphView {
  nodes: GraphNodeSnap[]
  edges: GraphEdgeSnap[]
  active?: string[]
  visited?: string[]
  path?: string[]
}

export interface Step {
  title: string
  detail: string
  array?: ArrayView
  buckets?: BucketView[]
  activeBucket?: number
  tree?: TreeNodeSnap[]
  activeTree?: string[]
  trie?: TrieNodeSnap[]
  trieActive?: string[]
  queue?: QueueView
  stack?: string[]
  graph?: GraphView
}

export interface Scenario {
  id: string
  name: string
  structure: string
  complexity: string
  blurb: string
  concept: string
  build: () => Step[]
}
