import type { Mark, Scenario, Step } from "./types"

function snap(
  steps: Step[],
  items: number[],
  marks: Record<number, Mark>,
  title: string,
  detail: string
) {
  steps.push({
    title,
    detail,
    array: { items: items.map(String), marks: { ...marks } },
  })
}

// ------------------------------------------------------------ merge sort
function mergeSortSteps(): Step[] {
  const a = [38, 27, 43, 3, 9, 82, 10, 55]
  const steps: Step[] = []
  snap(steps, a, {}, "Initial array", "Merge sort splits the array in half until each piece has one element, then merges sorted halves.")

  const sort = (lo: number, hi: number) => {
    if (lo >= hi) return
    const mid = Math.floor((lo + hi) / 2)
    snap(steps, a, {}, `Split [${lo}..${hi}]`, `Divide at index ${mid}: left [${lo}..${mid}], right [${mid + 1}..${hi}].`)
    sort(lo, mid)
    sort(mid + 1, hi)
    merge(lo, mid, hi)
  }

  const merge = (lo: number, mid: number, hi: number) => {
    const left = a.slice(lo, mid + 1)
    const right = a.slice(mid + 1, hi + 1)
    let i = 0
    let j = 0
    let k = lo
    while (i < left.length && j < right.length) {
      const marks: Record<number, Mark> = { [k]: "active" }
      marks[lo + i] = "compare"
      marks[mid + 1 + j] = "compare"
      snap(
        steps,
        a,
        marks,
        "Compare fronts",
        `Left front ${left[i]} vs right front ${right[j]} -> take ${left[i] <= right[j] ? left[i] : right[j]}.`
      )
      if (left[i] <= right[j]) a[k++] = left[i++]
      else a[k++] = right[j++]
      snap(steps, a, { [k - 1]: "done" }, "Write back", `Placed ${a[k - 1]} at index ${k - 1}.`)
    }
    while (i < left.length) {
      a[k] = left[i]
      snap(steps, a, { [k]: "done" }, "Drain left", `No right elements left; copy ${a[k]} to index ${k}.`)
      k++
      i++
    }
    while (j < right.length) {
      a[k] = right[j]
      snap(steps, a, { [k]: "done" }, "Drain right", `No left elements left; copy ${a[k]} to index ${k}.`)
      k++
      j++
    }
    const done: Record<number, Mark> = {}
    for (let x = lo; x <= hi; x++) done[x] = "done"
    snap(steps, a, done, `Merged [${lo}..${hi}]`, `This run is now sorted: [${a.slice(lo, hi + 1).join(", ")}].`)
  }

  sort(0, a.length - 1)
  snap(steps, a, Object.fromEntries(a.map((_, i) => [i, "done" as Mark])), "Sorted", "Merge sort complete. Stable, O(n log n) time, O(n) extra space.")
  return steps
}

// ------------------------------------------------------------ quick sort
function quickSortSteps(): Step[] {
  const a = [42, 17, 8, 33, 25, 4, 19, 30]
  const steps: Step[] = []
  snap(steps, a, {}, "Initial array", "Quick sort picks a pivot and partitions smaller values left, larger values right, then recurses.")

  const partition = (lo: number, hi: number): number => {
    const pivot = a[hi]
    snap(steps, a, { [hi]: "active" }, `Choose pivot ${pivot}`, `Pivot is the last element of [${lo}..${hi}], index ${hi}.`)
    let i = lo
    for (let j = lo; j < hi; j++) {
      snap(steps, a, { [j]: "compare", [hi]: "active" }, `Compare ${a[j]} with pivot`, a[j] < pivot ? `${a[j]} < ${pivot}: it belongs on the left.` : `${a[j]} >= ${pivot}: leave it on the right.`)
      if (a[j] < pivot) {
        if (i !== j) {
          ;[a[i], a[j]] = [a[j], a[i]]
          snap(steps, a, { [i]: "swap", [j]: "swap" }, "Swap", `Moved ${a[i]} to index ${i} and ${a[j]} to index ${j}.`)
        }
        i++
      }
    }
    ;[a[i], a[hi]] = [a[hi], a[i]]
    snap(steps, a, { [i]: "done" }, "Place pivot", `Pivot ${pivot} now sits at its final index ${i}.`)
    return i
  }

  const sort = (lo: number, hi: number) => {
    if (lo >= hi) return
    const p = partition(lo, hi)
    sort(lo, p - 1)
    sort(p + 1, hi)
  }
  sort(0, a.length - 1)
  snap(steps, a, Object.fromEntries(a.map((_, i) => [i, "done" as Mark])), "Sorted", "Quick sort complete. Average O(n log n), worst case O(n²) on already-sorted input with a bad pivot.")
  return steps
}

// ------------------------------------------------------------ insertion sort
function insertionSortSteps(): Step[] {
  const a = [29, 10, 14, 37, 13, 5, 22]
  const steps: Step[] = []
  snap(steps, a, {}, "Initial array", "Insertion sort grows a sorted prefix by inserting each new element into its correct place.")

  for (let i = 1; i < a.length; i++) {
    const key = a[i]
    snap(steps, a, { [i]: "active" }, `Pick ${key}`, `Index ${i} is the next element to insert into the sorted prefix [0..${i - 1}].`)
    let j = i - 1
    while (j >= 0 && a[j] > key) {
      snap(steps, a, { [j]: "compare", [j + 1]: "active" }, `Compare ${a[j]} > ${key}`, "Shift the larger value one slot right.")
      a[j + 1] = a[j]
      snap(steps, a, { [j + 1]: "swap" }, "Shift", `${a[j + 1]} moved to index ${j + 1}.`)
      j--
    }
    a[j + 1] = key
    const done: Record<number, Mark> = {}
    for (let k = 0; k <= i; k++) done[k] = "done"
    snap(steps, a, done, `Insert ${key}`, `Placed at index ${j + 1}; prefix is sorted.`)
  }
  snap(steps, a, Object.fromEntries(a.map((_, i) => [i, "done" as Mark])), "Sorted", "Insertion sort complete. O(n²) worst case, O(n) on nearly sorted data, and stable.")
  return steps
}

export const sortScenarios: Scenario[] = [
  {
    id: "merge-sort",
    name: "Merge sort",
    structure: "Divide & conquer",
    complexity: "O(n log n) time · O(n) space",
    blurb: "Recursively split, then merge sorted halves while comparing fronts.",
    concept: "Used by the console core to order 1,200 events chronologically before indexing.",
    build: mergeSortSteps,
  },
  {
    id: "quick-sort",
    name: "Quick sort",
    structure: "Partitioning",
    complexity: "O(n log n) average · O(n²) worst",
    blurb: "Lomuto partition around a pivot, then recurse on both sides.",
    concept: "Used to rank devices by event volume for analytics.",
    build: quickSortSteps,
  },
  {
    id: "insertion-sort",
    name: "Insertion sort",
    structure: "Incremental",
    complexity: "O(n²) time · O(1) space",
    blurb: "Insert each element into the sorted prefix, shifting larger values right.",
    concept: "Used to order alerts by severity in the alert workflow.",
    build: insertionSortSteps,
  },
]
