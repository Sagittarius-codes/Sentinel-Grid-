import { coreScenarios } from "./core"
import { sortScenarios } from "./sorts"
import { treeScenarios } from "./trees"
import type { Scenario } from "./types"

export const scenarios: Scenario[] = [...coreScenarios, ...treeScenarios, ...sortScenarios]

export function scenarioById(id: string): Scenario {
  return scenarios.find((s) => s.id === id) ?? scenarios[0]
}

export type { ArrayView, GraphView, Mark, QueueView, Scenario, Step, TreeNodeSnap, TrieNodeSnap } from "./types"
