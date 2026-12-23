// React bridge over the simulation core.
//
// The core keeps the C++ style of mutable global state; this store exposes a
// version counter so components can subscribe and re-render after actions.
import * as core from "./core";

let version = 0;
const listeners = new Set<() => void>();

export function subscribe(listener: () => void): () => void {
  listeners.add(listener);
  return () => {
    listeners.delete(listener);
  };
}

export function getVersion(): number {
  return version;
}

export function notify(): void {
  version++;
  for (const listener of listeners) listener();
}

/** Runs a mutation on the core and notifies every subscriber. */
export function act<T>(fn: () => T): T {
  const result = fn();
  notify();
  return result;
}

export function initWorld(): void {
  act(() => {
    core.initTopology();
    core.initDetection();
  });
}

export function generate(count = 1200): number {
  return act(() => core.generateEvents(count));
}

export function processQueue(): number {
  return act(() => core.processEventQueue());
}

export function detect(): number {
  return act(() => core.runDetection());
}

export function resetAll(): void {
  act(() => {
    core.resetEvents();
    core.queueClear();
    core.hashClear();
    core.avlClear();
    core.state.ipTrie = core.trieClear(core.state.ipTrie);
    core.initTopology();
    core.initDetection();
  });
}

export function saveState(): Record<string, string> {
  return core.serializeState();
}

export function loadState(files: Record<string, string>): core.LoadResult {
  return act(() => core.loadState(files));
}

/** The scripted demo: fresh world, 1,200 events, detection, 3 alerts, 2 closed. */
export function runFullDemo(): string {
  return act(() => {
    core.initTopology();
    core.initDetection();
    core.generateEvents(1200);
    core.processEventQueue();
    const created = core.runDetection();
    const processed: number[] = [];
    for (let k = 0; k < 3; k++) processed.push(core.processNextAlert());
    if (processed[0] >= 0) core.updateAlertStatus(processed[0], core.ALERT_RESOLVED);
    if (processed[1] >= 0) core.updateAlertStatus(processed[1], core.ALERT_FALSE_POSITIVE);
    return `Demo complete: ${created} alerts (${core.state.suppressedAlertCount} duplicates suppressed), ` +
      `3 processed in priority order, 2 closed. Simulated clock: ${core.state.simNow} min.`;
  });
}
