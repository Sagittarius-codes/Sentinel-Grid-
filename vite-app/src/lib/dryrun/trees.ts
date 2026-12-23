import type { Scenario, Step, TreeNodeSnap, TrieNodeSnap } from "./types"

// =================================================================== AVL
interface ANode {
  key: number
  left: ANode | null
  right: ANode | null
  height: number
}

const height = (n: ANode | null): number => (n ? n.height : 0)
const update = (n: ANode) => {
  n.height = 1 + Math.max(height(n.left), height(n.right))
}
const rotateRight = (y: ANode): ANode => {
  const x = y.left as ANode
  const t = x.right
  x.right = y
  y.left = t
  update(y)
  update(x)
  return x
}
const rotateLeft = (x: ANode): ANode => {
  const y = x.right as ANode
  const t = y.left
  y.left = x
  x.right = t
  update(x)
  update(y)
  return y
}

function avlSteps(): Step[] {
  let root: ANode | null = null
  const steps: Step[] = []

  const snapshot = (): TreeNodeSnap[] => {
    const out: TreeNodeSnap[] = []
    let order = 0
    const walk = (n: ANode | null, parent: string | undefined, depth: number) => {
      if (!n) return
      const id = String(n.key)
      walk(n.left, id, depth + 1)
      out.push({ id, label: id, parent, order: order++, depth })
      walk(n.right, id, depth + 1)
    }
    walk(root, undefined, 0)
    return out
  }
  const push = (title: string, detail: string, active: string[] = []) => {
    steps.push({ title, detail, tree: snapshot(), activeTree: active })
  }

  const insert = (key: number) => {
    if (!root) {
      root = { key, left: null, right: null, height: 1 }
      push(`Insert ${key} as root`, "The tree was empty, so the new key becomes the root.")
      return
    }
    const path: ANode[] = []
    let cur: ANode | null = root
    while (cur) {
      path.push(cur)
      const goLeft: boolean = key < cur.key
      push(
        `Compare ${key} with ${cur.key}`,
        goLeft ? `${key} < ${cur.key}: walk left.` : `${key} > ${cur.key}: walk right.`,
        [String(cur.key)]
      )
      cur = goLeft ? cur.left : cur.right
    }
    const parent = path[path.length - 1]
    const node: ANode = { key, left: null, right: null, height: 1 }
    if (key < parent.key) parent.left = node
    else parent.right = node
    push(`Insert ${key}`, `Attached as a leaf under ${parent.key}.`, [String(key)])

    for (let i = path.length - 1; i >= 0; i--) {
      const n = path[i]
      update(n)
      const balance = height(n.left) - height(n.right)
      if (Math.abs(balance) <= 1) continue
      const parentOf = i > 0 ? path[i - 1] : null
      let newSub: ANode
      if (balance > 1) {
        const child = n.left as ANode
        if (height(child.left) < height(child.right)) {
          n.left = rotateLeft(child)
          push(
            `Left rotation at ${child.key}`,
            `Left-right case: the left child is right-heavy. First rotate ${child.key} left.`,
            [String(child.key), String(n.key)]
          )
        }
        newSub = rotateRight(n)
        // Re-attach before recording so the snapshot shows the whole tree,
        // not a subtree detached from its parent for one step.
        if (!parentOf) root = newSub
        else if (parentOf.left === n) parentOf.left = newSub
        else parentOf.right = newSub
        push(
          `Right rotation at ${n.key}`,
          `Left-heavy subtree (balance ${balance}). Rotating right around ${n.key} restores the AVL property.`,
          [String(n.key), String(newSub.key)]
        )
      } else {
        const child = n.right as ANode
        if (height(child.right) < height(child.left)) {
          n.right = rotateRight(child)
          push(
            `Right rotation at ${child.key}`,
            `Right-left case: the right child is left-heavy. First rotate ${child.key} right.`,
            [String(child.key), String(n.key)]
          )
        }
        newSub = rotateLeft(n)
        if (!parentOf) root = newSub
        else if (parentOf.left === n) parentOf.left = newSub
        else parentOf.right = newSub
        push(
          `Left rotation at ${n.key}`,
          `Right-heavy subtree (balance ${balance}). Rotating left around ${n.key} restores the AVL property.`,
          [String(n.key), String(newSub.key)]
        )
      }
    }
  }

  push("Empty AVL tree", "An AVL tree keeps every node's left and right subtree heights within 1 of each other.")
  for (const key of [30, 20, 10, 25, 28, 40, 50]) insert(key)
  push(
    "Final AVL tree",
    "Every insertion has been rebalanced, so the height stays logarithmic. Lookup, insert and delete are O(log n)."
  )
  return steps
}

// =================================================================== TRIE
interface TNode {
  id: string
  label: string
  depth: number
  terminal: boolean
  children: Map<string, TNode>
}

function trieSteps(): Step[] {
  const root: TNode = { id: "root", label: "root", depth: 0, terminal: false, children: new Map() }
  const steps: Step[] = []

  const snapshot = (): TrieNodeSnap[] => {
    const out: TrieNodeSnap[] = []
    const walk = (n: TNode, parent?: string) => {
      out.push({ id: n.id, label: n.label, depth: n.depth, parent, terminal: n.terminal })
      for (const c of [...n.children.values()].sort((a, b) => a.label.localeCompare(b.label))) walk(c, n.id)
    }
    walk(root)
    return out
  }
  const push = (title: string, detail: string, active: string[] = []) => {
    steps.push({ title, detail, trie: snapshot(), trieActive: active })
  }

  const insert = (ip: string) => {
    const segments = ip.split(".")
    let cur = root
    const path: string[] = [root.id]
    push(`Insert ${ip}`, "Each IPv4 octet becomes one trie level, so shared prefixes share nodes.")
    segments.forEach((seg, i) => {
      let child = cur.children.get(seg)
      if (!child) {
        child = {
          id: `${cur.id}.${seg}`,
          label: seg,
          depth: i + 1,
          terminal: false,
          children: new Map(),
        }
        cur.children.set(seg, child)
        path.push(child.id)
        push(`Create octet "${seg}"`, `No child "${seg}" yet under "${cur.label}", so allocate a new node at depth ${i + 1}.`, [...path])
      } else {
        path.push(child.id)
        push(`Reuse octet "${seg}"`, `Child "${seg}" already exists under "${cur.label}" - shared prefix, no new node.`, [...path])
      }
      cur = child
    })
    cur.terminal = true
    push(`Mark ${ip} terminal`, "The last octet node is flagged terminal so an exact-IP lookup can succeed here.", [...path])
  }

  const search = (prefix: string) => {
    const segments = prefix.split(".").filter(Boolean)
    let cur = root
    const path: string[] = [root.id]
    for (const seg of segments) {
      const child = cur.children.get(seg)
      if (!child) {
        push(`Search "${prefix}" - miss`, `No child "${seg}" under "${cur.label}". The prefix is not present.`, [...path])
        return
      }
      path.push(child.id)
      push(`Search "${prefix}" - match "${seg}"`, `Followed the "${seg}" edge to depth ${child.depth}.`, [...path])
      cur = child
    }
    push(
      `Prefix "${prefix}" found`,
      "Everything below this node shares the prefix, which is how suspicious-prefix matching works."
    )
  }

  push("Empty trie", "A trie stores strings character-by-character (here octet-by-octet) along tree paths.")
  for (const ip of ["203.0.113.66", "198.51.100.23", "203.0.114.10"]) insert(ip)
  search("203.0.")
  search("192.168.")
  push("Why a trie here?", "IP-prefix lookups cost O(length of the IP), independent of how many addresses are stored.")
  return steps
}

export const treeScenarios: Scenario[] = [
  {
    id: "avl",
    name: "AVL tree",
    structure: "Self-balancing BST",
    complexity: "O(log n) search/insert/delete",
    blurb: "Insert keys and watch single and double rotations rebalance the tree.",
    concept: "Indexes events by timestamp so the suspicious timeline can be walked in order.",
    build: avlSteps,
  },
  {
    id: "trie",
    name: "Trie",
    structure: "Prefix tree",
    complexity: "O(k) per operation, k = key length",
    blurb: "Insert IP addresses octet by octet and search a suspicious prefix.",
    concept: "Matches suspicious IPs and prefixes, and indexes every observed IP for prefix search.",
    build: trieSteps,
  },
]
