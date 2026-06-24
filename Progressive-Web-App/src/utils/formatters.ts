export const C = {
  bg:         "#0a0f1e",
  surface:    "#111827",
  border:     "#1f2937",
  borderMid:  "#374151",
  blue:       "#3b82f6",
  green:      "#10b981",
  amber:      "#f59e0b",
  red:        "#ef4444",
  text:       "#f9fafb",
  textSec:    "#9ca3af",
  textMuted:  "#6b7280",
};

export function fmtHHMM(iso: string) {
  if (!iso) return "--:--";
  const d = new Date(iso);
  if (isNaN(d.getTime())) return "--:--";
  return `${String(d.getHours()).padStart(2, "0")}:${String(d.getMinutes()).padStart(2, "0")}`;
}

export function relativeTime(iso: string) {
  if (!iso) return "never";
  const diffMs = Date.now() - new Date(iso).getTime();
  if (isNaN(diffMs)) return "never";
  const mins = Math.floor(diffMs / 60000);
  if (mins < 1)  return "just now";
  if (mins < 60) return `${mins} minute${mins !== 1 ? "s" : ""} ago`;
  const hrs = Math.floor(mins / 60);
  if (hrs < 24)  return `${hrs} hour${hrs !== 1 ? "s" : ""} ago`;
  return `${Math.floor(hrs / 24)} days ago`;
}

export function fmtDateTime(iso: string) {
  if (!iso) return "";
  const d = new Date(iso);
  if (isNaN(d.getTime())) return "";
  return d.toLocaleString("en-GB", {
    day: "2-digit", month: "short", year: "numeric",
    hour: "2-digit", minute: "2-digit",
  });
}

export function severityColors(pct: number) {
  if (pct < 15) return { tint: "rgba(16,185,129,0.07)", border: C.green,  label: "CLEAN",   color: C.green  };
  if (pct < 25) return { tint: "rgba(245,158,11,0.08)", border: C.amber,  label: "WARNING", color: C.amber  };
  return          { tint: "rgba(239,68,68,0.08)",        border: C.red,    label: "ALERT",   color: C.red    };
}

export function daysColor(days: number) {
  if (days < 3)  return C.red;
  if (days < 7)  return C.amber;
  return C.green;
}
