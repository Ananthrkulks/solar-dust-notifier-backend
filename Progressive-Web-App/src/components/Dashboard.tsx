import { useEffect, useLayoutEffect, useRef, useState } from "react";
import {
  LineChart, Line, XAxis, YAxis, CartesianGrid, Tooltip,
  ResponsiveContainer, ReferenceLine,
} from "recharts";
import gsap from "gsap";
import { useReadings } from "../hooks/useReadings";
import {
  C,
  fmtHHMM,
  relativeTime,
  severityColors,
  daysColor,
} from "../utils/formatters";

/* ─── Sub-components ─────────────────────────────────────────── */
function Divider() {
  return <div style={{ height: 1, background: C.border, margin: "0 0 16px" }} />;
}

function MetricCard({
  label, value, unit, color, sub,
}: { label: string; value: string | number; unit?: string; color?: string; sub?: string }) {
  return (
    <div style={{
      flex: 1, minWidth: 0,
      background: C.bg,
      border: `1px solid ${C.border}`,
      padding: "12px 14px",
    }}>
      <div style={{ fontSize: 10, color: C.textMuted, letterSpacing: "0.1em", fontWeight: 600, marginBottom: 8 }}>
        {label}
      </div>
      <div style={{
        fontFamily: "'JetBrains Mono','Fira Mono','Courier New',monospace",
        fontSize: 24, fontWeight: 700, letterSpacing: "-0.01em",
        color: color ?? C.text,
        lineHeight: 1,
      }}>
        {value}
        {unit && <span style={{ fontSize: 12, color: C.textMuted, marginLeft: 4 }}>{unit}</span>}
      </div>
      {sub && <div style={{ marginTop: 6, fontSize: 10, color: C.textMuted }}>{sub}</div>}
    </div>
  );
}

const ChartTooltip = ({ active, payload, label }: any) => {
  if (!active || !payload?.length) return null;
  return (
    <div style={{
      background: C.surface, border: `1px solid ${C.border}`,
      padding: "8px 12px", fontSize: 11,
    }}>
      <div style={{ color: C.textMuted, marginBottom: 3 }}>{label}</div>
      <div style={{ color: C.blue, fontFamily: "monospace", fontWeight: 700 }}>
        {payload[0].value}%
      </div>
    </div>
  );
};

/* ─── Main dashboard ─────────────────────────────────────────── */
export function Dashboard() {
  const containerRef = useRef<HTMLDivElement>(null);
  const heroNumRef = useRef<HTMLSpanElement>(null);
  const heroCardRef = useRef<HTMLDivElement>(null);

  const {
    readings,
    latest,
    insights,
    loading,
    error,
    refetch,
    socketConnected,
  } = useReadings("solar_01");

  const [displayNum, setDisplayNum] = useState(0);
  const [elapsed, setElapsed] = useState(0);

  const currentSoiling = latest?.ldr?.soilingCorrectedPct ?? 0;
  const severity = severityColors(currentSoiling);
  const isAlert = currentSoiling >= 25;
  const isRaining = latest?.rain?.isRaining ?? false;
  const bootIndex = latest?.bootIndex ?? 0;

  /* Elapsed seconds since "last fetch" */
  useEffect(() => {
    const id = setInterval(() => setElapsed(e => e + 1), 1000);
    return () => clearInterval(id);
  }, []);

  useEffect(() => {
    setElapsed(0);
  }, [latest]);

  /* GSAP entrance on mount */
  useLayoutEffect(() => {
    if (!containerRef.current) return;

    const ctx = gsap.context(() => {
      /* Stagger card entrance */
      gsap.from(".gsap-card", {
        y: 24, opacity: 0,
        duration: 0.55, stagger: 0.09,
        ease: "power2.out",
        clearProps: "transform,opacity",
      });
    }, containerRef);

    return () => ctx.revert();
  }, []);

  /* Animating soiling number count-up whenever currentSoiling changes */
  useEffect(() => {
    const counter = { val: displayNum };
    gsap.to(counter, {
      val: currentSoiling,
      duration: 1.4,
      ease: "power2.out",
      onUpdate: () => setDisplayNum(parseFloat(counter.val.toFixed(1))),
    });
  }, [currentSoiling]);

  /* Pulsing glow in alert state */
  useEffect(() => {
    if (!isAlert || !heroCardRef.current) return;

    const anim = gsap.to(heroCardRef.current, {
      boxShadow: `0 0 28px 4px rgba(239,68,68,0.45)`,
      repeat: -1,
      yoyo: true,
      duration: 1.2,
      ease: "power1.inOut",
    });

    return () => {
      anim.kill();
      if (heroCardRef.current) heroCardRef.current.style.boxShadow = "";
    };
  }, [isAlert]);

  const fmtElapsed = (() => {
    if (elapsed < 60) return `${elapsed}s ago`;
    const m = Math.floor(elapsed / 60);
    return `${m}m ${elapsed % 60}s ago`;
  })();

  if (loading) {
    return (
      <div style={{
        background: C.bg,
        minHeight: "100vh",
        display: "flex",
        alignItems: "center",
        justifyContent: "center",
        fontFamily: "'Inter', sans-serif",
        color: C.textSec
      }}>
        <div style={{ textAlign: "center" }}>
          <div style={{ fontSize: 24, fontWeight: 700, marginBottom: 8, letterSpacing: "0.05em", color: C.text }}>
            SOLAR DUST NOTIFIER
          </div>
          <div style={{ fontSize: 14, color: C.textMuted }}>
            Connecting to backend & loading telemetry...
          </div>
        </div>
      </div>
    );
  }

  if (error) {
    return (
      <div style={{
        background: C.bg,
        minHeight: "100vh",
        display: "flex",
        alignItems: "center",
        justifyContent: "center",
        fontFamily: "'Inter', sans-serif",
        color: C.textSec,
        padding: 20
      }}>
        <div style={{
          textAlign: "center",
          maxWidth: 420,
          border: `1px solid ${C.red}`,
          padding: "24px 16px",
          background: "rgba(239,68,68,0.05)"
        }}>
          <div style={{ fontSize: 20, fontWeight: 700, marginBottom: 12, color: C.red }}>
            Connection Error
          </div>
          <div style={{ fontSize: 13, color: C.textSec, marginBottom: 20, lineHeight: 1.5 }}>
            Could not connect to the backend server at <code style={{ background: "#000", padding: "2px 4px", fontSize: 11 }}>{import.meta.env.VITE_BACKEND_URL}</code>.
          </div>
          <button
            style={{
              fontSize: 11, fontWeight: 700, color: C.blue,
              background: "transparent", border: `1px solid ${C.blue}`,
              padding: "6px 16px", cursor: "pointer",
              letterSpacing: "0.05em"
            }}
            onClick={() => refetch()}
          >
            TRY AGAIN
          </button>
        </div>
      </div>
    );
  }

  // Pre-process chart data (newest is first in readings, so reverse it for the chart's chronological left-to-right display)
  const chartData = [...readings]
    .reverse()
    .filter(r => r.ldr?.isDaylight && r.ldr?.baselineValid)
    .map(r => ({
      time: fmtHHMM(r.createdAt),
      soiling: Math.round((r.ldr?.soilingCorrectedPct ?? 0) * 10) / 10,
    }));

  const alertReadings = readings.filter(r => r.alert?.fired).slice(0, 5);

  const rawRows = [
    { k: "Ambient ADC",   v: latest?.ldr?.ambientRaw ?? "----",  u: "raw" },
    { k: "Reference ADC", v: latest?.ldr?.referenceRaw ?? "----",  u: "raw" },
    { k: "Raw Ratio",     v: (latest?.ldr?.ambientRaw && latest?.ldr?.referenceRaw) ? (latest.ldr.ambientRaw / latest.ldr.referenceRaw).toFixed(4) : "----", u: "" },
    { k: "Avg Ratio",     v: latest?.ldr?.avgRatio?.toFixed(4) ?? "----", u: "" },
    { k: "Baseline",      v: latest?.ldr?.baseline?.toFixed(4) ?? "----", u: "" },
    { k: "Soiling Raw",   v: latest?.ldr?.soilingRawPct?.toFixed(1) ?? "----",  u: "%" },
    { k: "Soiling Corr.", v: latest?.ldr?.soilingCorrectedPct?.toFixed(1) ?? "----",  u: "%" },
    { k: "Boot Index",    v: latest?.bootIndex !== undefined ? String(latest.bootIndex) : "----",    u: "" },
  ];

  return (
    <div
      ref={containerRef}
      style={{
        background: C.bg,
        minHeight: "100vh",
        fontFamily: "'Inter','Helvetica Neue',sans-serif",
        color: C.text,
        overflowX: "hidden",
      }}
    >
      {/* ── Sticky header ───────────────────────────────────── */}
      <div style={{
        position: "sticky", top: 0, zIndex: 50,
        background: C.bg,
        borderBottom: `1px solid ${C.border}`,
        padding: "10px 16px",
      }}>
        <div style={{ maxWidth: 680, margin: "0 auto" }}>
          <div style={{ display: "flex", alignItems: "center", justifyContent: "space-between" }}>
            <span style={{ fontSize: 13, fontWeight: 700, letterSpacing: "0.04em" }}>
              SOLAR DUST NOTIFIER
            </span>
            <div style={{ display: "flex", alignItems: "center", gap: 6 }}>
              <div style={{
                width: 8, height: 8, borderRadius: "50%",
                background: socketConnected ? C.green : C.red,
                boxShadow: socketConnected ? `0 0 6px ${C.green}` : "none",
              }} />
              <span style={{
                fontSize: 10,
                color: socketConnected ? C.green : C.red,
                fontWeight: 600,
                letterSpacing: "0.06em"
              }}>
                {socketConnected ? "LIVE" : "OFFLINE"}
              </span>
            </div>
          </div>
          <div style={{ fontSize: 10, color: C.textMuted, marginTop: 2 }}>
            {latest?.deviceId ?? "solar_01"} · {latest?.location ?? "Rooftop Array A"} · ESP32-S3
          </div>
        </div>
      </div>

      {/* ── Page body ───────────────────────────────────────── */}
      <div style={{ maxWidth: 680, margin: "0 auto", padding: "16px 16px 40px" }}>

        {/* ── Primary Status Card ─────────────────────────── */}
        <div
          ref={heroCardRef}
          className="gsap-card"
          style={{
            background: severity.tint,
            border: `1px solid ${severity.border}`,
            padding: "20px",
            marginBottom: 12,
          }}
        >
          {/* Status label */}
          <div style={{ display: "flex", alignItems: "center", justifyContent: "space-between", marginBottom: 12 }}>
            <span style={{ fontSize: 10, color: C.textMuted, letterSpacing: "0.1em", fontWeight: 600 }}>
              SOILING INDEX
            </span>
            <span style={{
              fontSize: 10, fontWeight: 700, letterSpacing: "0.1em",
              color: severity.color,
              padding: "2px 8px",
              border: `1px solid ${severity.border}`,
              background: `${severity.border}22`,
            }}>
              {severity.label}
            </span>
          </div>

          {/* Big number */}
          <div style={{ display: "flex", alignItems: "baseline", gap: 4, marginBottom: 4 }}>
            <span
              ref={heroNumRef}
              style={{
                fontFamily: "'JetBrains Mono','Fira Mono','Courier New',monospace",
                fontSize: 72,
                fontWeight: 800,
                lineHeight: 1,
                color: severity.color,
                letterSpacing: "-0.04em",
                minWidth: 160,
                display: "inline-block",
              }}
            >
              {displayNum.toFixed(1)}
            </span>
            <span style={{ fontSize: 32, fontWeight: 700, color: severity.color, opacity: 0.7 }}>%</span>
          </div>

          <Divider />

          {/* Stats row */}
          <div style={{ display: "grid", gridTemplateColumns: "repeat(3,1fr)", gap: 12 }}>
            {[
              { label: "EST. POWER LOSS",  value: `~${(currentSoiling * 0.5).toFixed(1)}%`, color: C.amber },
              {
                label: "DAYS TO ALERT",
                value: insights?.prediction?.daysUntilAlert !== undefined ? String(insights.prediction.daysUntilAlert) : "--",
                color: daysColor(insights?.prediction?.daysUntilAlert ?? 10)
              },
              { label: "BOOT INDEX",       value: String(bootIndex), color: C.textSec },
            ].map(s => (
              <div key={s.label}>
                <div style={{ fontSize: 9, color: C.textMuted, letterSpacing: "0.08em", marginBottom: 4 }}>{s.label}</div>
                <div style={{
                  fontFamily: "'JetBrains Mono','Fira Mono','Courier New',monospace",
                  fontSize: 18, fontWeight: 700, color: s.color,
                }}>
                  {s.value}
                </div>
              </div>
            ))}
          </div>

          {/* Baseline & daylight flags */}
          <div style={{ marginTop: 12, display: "flex", gap: 16 }}>
            {[
              { label: "DAYLIGHT",       ok: latest?.ldr?.isDaylight ?? false },
              { label: "BASELINE VALID", ok: latest?.ldr?.baselineValid ?? false },
            ].map(f => (
              <div key={f.label} style={{ display: "flex", alignItems: "center", gap: 5 }}>
                <div style={{
                  width: 6, height: 6, borderRadius: "50%",
                  background: f.ok ? C.green : C.red,
                }} />
                <span style={{ fontSize: 9, color: C.textMuted, letterSpacing: "0.08em" }}>{f.label}</span>
              </div>
            ))}
          </div>
        </div>

        {/* ── Rain / Weather Bar ──────────────────────────── */}
        <div
          className="gsap-card"
          style={{
            background: isRaining ? "rgba(59,130,246,0.06)" : C.surface,
            border: `1px solid ${isRaining ? "rgba(59,130,246,0.35)" : C.border}`,
            padding: "12px 16px",
            marginBottom: 12,
            display: "flex",
            alignItems: "center",
            justifyContent: "space-between",
          }}
        >
          <div style={{ display: "flex", alignItems: "center", gap: 10 }}>
            {/* Droplet icon */}
            <svg width="16" height="16" viewBox="0 0 24 24" fill="none"
              stroke={isRaining ? "#60a5fa" : C.textMuted} strokeWidth="2" strokeLinecap="round">
              <path d="M12 2C6 10 4 13.5 4 16a8 8 0 0 0 16 0c0-2.5-2-6-8-14z"/>
            </svg>
            <span style={{
              fontSize: 12, fontWeight: 700, letterSpacing: "0.08em",
              color: isRaining ? "#60a5fa" : C.textMuted,
            }}>
              {isRaining ? "WET" : "DRY"}
            </span>
            <span style={{ fontSize: 11, color: C.textMuted }}>
              {isRaining ? "Rain detected — natural cleaning in progress" : "Panels accumulating dust"}
            </span>
          </div>
          <div style={{ display: "flex", gap: 16, flexShrink: 0 }}>
            <div style={{ textAlign: "right" }}>
              <div style={{ fontSize: 9, color: C.textMuted, letterSpacing: "0.06em" }}>ADC</div>
              <div style={{ fontFamily: "monospace", fontSize: 12, color: C.textSec }}>
                {latest?.rain?.rawADC !== undefined ? latest.rain.rawADC : "----"}
              </div>
            </div>
            <div style={{ textAlign: "right" }}>
              <div style={{ fontSize: 9, color: C.textMuted, letterSpacing: "0.06em" }}>MOISTURE</div>
              <div style={{ fontFamily: "monospace", fontSize: 12, color: C.textSec }}>
                {latest?.rain?.moisturePct !== undefined ? `${latest.rain.moisturePct}%` : "----"}
              </div>
            </div>
          </div>
        </div>

        {/* ── Soiling History Chart ───────────────────────── */}
        <div
          className="gsap-card"
          style={{
            background: C.surface,
            border: `1px solid ${C.border}`,
            padding: "16px",
            marginBottom: 12,
          }}
        >
          <div style={{ marginBottom: 12 }}>
            <div style={{ fontSize: 11, fontWeight: 700, letterSpacing: "0.04em" }}>Soiling History</div>
            <div style={{ fontSize: 10, color: C.textMuted, marginTop: 2 }}>
              {chartData.length > 0
                ? `${chartData[0].time} – ${chartData[chartData.length - 1].time} · daylight readings only`
                : "No daylight readings available"}
            </div>
          </div>

          {/* Legend */}
          <div style={{ display: "flex", gap: 16, marginBottom: 10 }}>
            {[
              { color: C.red,   dash: true,  label: "Alert 25%" },
              { color: C.amber, dash: true,  label: "Warning 15%" },
              { color: C.blue,  dash: false, label: "Soiling %" },
            ].map(l => (
              <div key={l.label} style={{ display: "flex", alignItems: "center", gap: 5, fontSize: 10, color: C.textMuted }}>
                <svg width="20" height="8">
                  <line
                    x1="0" y1="4" x2="20" y2="4"
                    stroke={l.color}
                    strokeWidth="1.5"
                    strokeDasharray={l.dash ? "4 3" : "0"}
                  />
                </svg>
                {l.label}
              </div>
            ))}
          </div>

          <div style={{ overflowX: "auto" }}>
            <div style={{ minWidth: 320 }}>
              <ResponsiveContainer width="100%" height={180}>
                <LineChart data={chartData} margin={{ top: 4, right: 8, bottom: 0, left: -8 }}>
                  <CartesianGrid strokeDasharray="2 4" stroke={C.border} vertical={false} />
                  <XAxis
                    dataKey="time"
                    tick={{ fill: C.textMuted, fontSize: 9, fontFamily: "monospace" }}
                    tickLine={false}
                    axisLine={{ stroke: C.border }}
                    interval="preserveStartEnd"
                  />
                  <YAxis
                    domain={[0, 50]}
                    tick={{ fill: C.textMuted, fontSize: 9, fontFamily: "monospace" }}
                    tickLine={false}
                    axisLine={false}
                    tickFormatter={v => `${v}%`}
                    width={34}
                  />
                  <Tooltip content={<ChartTooltip />} />
                  <ReferenceLine
                    y={25} stroke={C.red} strokeDasharray="5 4" strokeWidth={1.2}
                    label={{ value: "Alert", fill: C.red, fontSize: 9, position: "insideTopRight" }}
                  />
                  <ReferenceLine
                    y={15} stroke={C.amber} strokeDasharray="5 4" strokeWidth={1.2}
                    label={{ value: "Warning", fill: C.amber, fontSize: 9, position: "insideTopRight" }}
                  />
                  <Line
                    type="monotone" dataKey="soiling"
                    stroke={C.blue} strokeWidth={2}
                    dot={false}
                    activeDot={{ r: 3, fill: C.blue, strokeWidth: 0 }}
                  />
                </LineChart>
              </ResponsiveContainer>
            </div>
          </div>
        </div>

        {/* ── AI Insights ─────────────────────────────────── */}
        <div
          className="gsap-card"
          style={{
            background: C.surface,
            border: `1px solid ${C.border}`,
            padding: "16px",
            marginBottom: 12,
          }}
        >
          <div style={{ fontSize: 11, fontWeight: 700, letterSpacing: "0.04em", marginBottom: 14 }}>
            AI Insights
          </div>

          {insights?.status === "insufficient_data" ? (
            <div style={{
              padding: "16px",
              background: C.bg,
              border: `1px solid ${C.border}`,
              fontSize: 12,
              color: C.textSec,
              textAlign: "center"
            }}>
              💡 Insufficient historical baseline data to compute AI insights.
              <br />
              <span style={{ fontSize: 10, color: C.textMuted }}>Accumulating readings from daylight cycles...</span>
            </div>
          ) : (
            <>
              <div style={{ display: "flex", gap: 8, marginBottom: 14 }}>
                <MetricCard
                  label="RATE"
                  value={insights?.soilingRatePerDay !== undefined ? insights.soilingRatePerDay.toFixed(1) : "--"}
                  unit="%/day"
                  sub={insights?.regression ? `R²=${insights.regression.rSquared?.toFixed(2)} · ${insights.regression.quality}` : "--"}
                />
                <MetricCard
                  label="DAYS TO CLEAN"
                  value={insights?.prediction?.daysUntilAlert !== undefined ? insights.prediction.daysUntilAlert : "--"}
                  unit="days"
                  color={insights?.prediction?.daysUntilAlert !== undefined ? daysColor(insights.prediction.daysUntilAlert) : C.text}
                  sub={insights?.prediction?.cleaningRecommended ? "⚠ Cleaning recommended" : "On track"}
                />
                <MetricCard
                  label="POWER LOSS"
                  value={insights?.efficiency?.estimatedPowerLossPct !== undefined ? insights.efficiency.estimatedPowerLossPct.toFixed(1) : "--"}
                  unit="%"
                  color={insights?.efficiency?.estimatedPowerLossPct > 10 ? C.red : C.amber}
                  sub="estimated"
                />
              </div>

              <div style={{
                padding: "10px 12px",
                background: C.bg,
                border: `1px solid ${C.border}`,
                borderLeft: `2px solid ${C.blue}`,
                fontSize: 11, color: C.textSec, lineHeight: 1.65,
              }}>
                {insights?.efficiency?.interpretation ?? "Awaiting insights calculation..."}
              </div>
            </>
          )}
        </div>

        {/* ── Recent Alerts ────────────────────────────────── */}
        {alertReadings.length > 0 && (
          <div
            className="gsap-card"
            style={{
              background: C.surface,
              border: `1px solid ${C.border}`,
              padding: "16px",
              marginBottom: 12,
            }}
          >
            <div style={{ fontSize: 11, fontWeight: 700, letterSpacing: "0.04em", marginBottom: 12 }}>
              Recent Alerts
            </div>
            <div style={{ display: "flex", flexDirection: "column", gap: 6 }}>
              {alertReadings.map((r, i) => (
                <div
                  key={i}
                  style={{
                    display: "flex",
                    alignItems: "center",
                    justifyContent: "space-between",
                    padding: "10px 12px",
                    background: "rgba(239,68,68,0.05)",
                    border: `1px solid rgba(239,68,68,0.2)`,
                  }}
                >
                  <div style={{ display: "flex", alignItems: "center", gap: 10 }}>
                    <span style={{
                      fontSize: 9, fontWeight: 700, letterSpacing: "0.1em",
                      color: C.red, padding: "2px 6px",
                      border: `1px solid rgba(239,68,68,0.4)`,
                      background: "rgba(239,68,68,0.1)",
                    }}>
                      ALERT
                    </span>
                    <span style={{
                      fontFamily: "'JetBrains Mono','Fira Mono','Courier New',monospace",
                      fontSize: 16, fontWeight: 700, color: C.red,
                    }}>
                      {(r.ldr?.soilingCorrectedPct ?? 0).toFixed(1)}%
                    </span>
                  </div>
                  <span style={{ fontSize: 10, color: C.textMuted }}>
                    {relativeTime(r.createdAt)}
                  </span>
                </div>
              ))}
            </div>
          </div>
        )}

        {/* ── Sensor Raw Data ──────────────────────────────── */}
        <div
          className="gsap-card"
          style={{
            background: C.surface,
            border: `1px solid ${C.border}`,
            padding: "16px",
            marginBottom: 12,
          }}
        >
          <div style={{ fontSize: 11, fontWeight: 700, letterSpacing: "0.04em", marginBottom: 12 }}>
            Raw Sensor Values
          </div>
          <div style={{
            display: "grid", gridTemplateColumns: "1fr 1fr",
            gap: 0,
          }}>
            {rawRows.map((row, i) => (
              <div key={row.k} style={{
                display: "flex",
                justifyContent: "space-between",
                alignItems: "center",
                padding: "7px 0",
                borderBottom: i < 6 ? `1px solid ${C.border}` : "none",
                borderRight: i % 2 === 0 ? `1px solid ${C.border}` : "none",
                paddingLeft: i % 2 === 1 ? 14 : 0,
                paddingRight: i % 2 === 0 ? 14 : 0,
              }}>
                <span style={{ fontSize: 10, color: C.textMuted }}>{row.k}</span>
                <span style={{
                  fontFamily: "'JetBrains Mono','Fira Mono','Courier New',monospace",
                  fontSize: 12, fontWeight: 600, color: C.text,
                }}>
                  {row.v}<span style={{ fontSize: 9, color: C.textMuted, marginLeft: 2 }}>{row.u}</span>
                </span>
              </div>
            ))}
          </div>
        </div>

        {/* ── Footer ──────────────────────────────────────── */}
        <div
          className="gsap-card"
          style={{
            background: C.surface,
            border: `1px solid ${C.border}`,
            padding: "12px 16px",
            display: "flex",
            alignItems: "center",
            justifyContent: "space-between",
            flexWrap: "wrap",
            gap: 10,
          }}
        >
          <div style={{ display: "flex", gap: 18, flexWrap: "wrap" }}>
            <div>
              <span style={{ fontSize: 9, color: C.textMuted, letterSpacing: "0.06em" }}>LAST TELEMETRY </span>
              <span style={{
                fontFamily: "monospace", fontSize: 11, color: C.textSec,
              }}>
                {latest ? fmtElapsed : "never"}
              </span>
            </div>
            <div style={{ display: "flex", alignItems: "center", gap: 5 }}>
              <div style={{
                width: 6, height: 6, borderRadius: "50%",
                background: socketConnected ? C.green : C.red,
                boxShadow: socketConnected ? `0 0 5px ${C.green}` : "none",
              }} />
              <span style={{
                fontSize: 10,
                color: socketConnected ? C.green : C.red,
                fontWeight: 600,
                letterSpacing: "0.06em"
              }}>
                {socketConnected ? "WS CONNECTED" : "WS DISCONNECTED"}
              </span>
            </div>
          </div>
          <button
            style={{
              fontSize: 10, fontWeight: 700, letterSpacing: "0.08em",
              color: C.blue, background: "transparent",
              border: `1px solid ${C.blue}`,
              padding: "5px 14px",
              cursor: "pointer",
            }}
            onClick={() => refetch()}
          >
            REFRESH
          </button>
        </div>
      </div>
    </div>
  );
}
