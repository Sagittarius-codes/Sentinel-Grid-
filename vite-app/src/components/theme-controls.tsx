import { useState } from "react";
import { Moon, Sun } from "lucide-react";
import { useTheme } from "@/components/theme-provider";
import { cn } from "@/lib/utils";

type Accent = "blue" | "green";

export function ThemeControls() {
  const { theme, setTheme } = useTheme();
  const [accent, setAccent] = useState<Accent>(() =>
    document.documentElement.dataset.accent === "green" ? "green" : "blue"
  );

  const isDark =
    theme === "dark" ||
    (theme === "system" && typeof window !== "undefined" && window.matchMedia("(prefers-color-scheme: dark)").matches);

  const applyAccent = (next: Accent) => {
    localStorage.setItem("accent", next);
    document.documentElement.dataset.accent = next;
    setAccent(next);
  };

  return (
    <div className="flex items-center gap-2">
      <div className="flex items-center gap-0.5 rounded-lg border border-border bg-muted/40 p-0.5">
        {(["blue", "green"] as const).map((a) => (
          <button
            key={a}
            onClick={() => applyAccent(a)}
            title={a === "blue" ? "Blue neon theme" : "Green neon theme"}
            className={cn(
              "flex h-7 items-center gap-1.5 rounded-md px-2 text-xs capitalize transition-all duration-200",
              accent === a ? "bg-background text-foreground shadow-sm" : "text-muted-foreground hover:text-foreground"
            )}
          >
            <span
              className={cn(
                "size-2 rounded-full transition-shadow",
                a === "blue" ? "bg-sky-400" : "bg-emerald-400",
                accent === a && (a === "blue" ? "shadow-[0_0_8px_#38bdf8]" : "shadow-[0_0_8px_#34d399]")
              )}
            />
            <span className="hidden sm:inline">{a}</span>
          </button>
        ))}
      </div>
      <button
        onClick={() => setTheme(isDark ? "light" : "dark")}
        title={isDark ? "Switch to light mode (d)" : "Switch to dark mode (d)"}
        aria-label="Toggle color mode"
        className="inline-flex size-9 items-center justify-center rounded-lg border border-border text-muted-foreground transition-colors hover:border-neon/50 hover:text-neon"
      >
        {isDark ? <Sun className="size-4" /> : <Moon className="size-4" />}
      </button>
    </div>
  );
}
