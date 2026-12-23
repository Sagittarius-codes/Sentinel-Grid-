import { createContext, useCallback, useContext, useRef, useState, type ReactNode } from "react";

const ToastContext = createContext<(message: string) => void>(() => {});

/** Minimal app-wide toast used for action feedback. */
export function ToastProvider({ children }: { children: ReactNode }) {
  const [message, setMessage] = useState<string | null>(null);
  const timer = useRef<number | undefined>(undefined);

  const push = useCallback((text: string) => {
    setMessage(text);
    window.clearTimeout(timer.current);
    timer.current = window.setTimeout(() => setMessage(null), 4200);
  }, []);

  return (
    <ToastContext.Provider value={push}>
      {children}
      {message && (
        <div className="pointer-events-none fixed bottom-6 left-1/2 z-50 max-w-[720px] -translate-x-1/2 rounded-lg border border-sky-500/40 bg-[#0d1a2c] px-4 py-2 text-sm text-sky-100 shadow-xl">
          {message}
        </div>
      )}
    </ToastContext.Provider>
  );
}

export function useToast(): (message: string) => void {
  return useContext(ToastContext);
}
