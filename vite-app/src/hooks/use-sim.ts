import { useSyncExternalStore } from "react";
import { getVersion, subscribe } from "@/sim/store";

/**
 * Subscribes the calling component to simulation mutations.
 * Returns a version number that changes after every action.
 */
export function useSim(): number {
  return useSyncExternalStore(subscribe, getVersion);
}
