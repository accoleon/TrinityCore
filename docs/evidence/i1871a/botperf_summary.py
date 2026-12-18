#!/usr/bin/env python3
"""Aggregate the Debug.perf.window rows of a bots-events.sqlite over a time window.

usage: botperf_summary.py <sqlite> <run_id> <from_epoch_ms> <to_epoch_ms>
Per timer: windows, calls/min, acted/min, mean_us (total/calls), the median and worst per-window
p95/p99 (log2 bucket upper bounds, capped at max), max_us, core_pct averaged over every window (a window with no calls counts 0); sorted by core_pct.
"""
import json, sqlite3, statistics, sys

db, run, t0, t1 = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = con.execute("SELECT t, payload FROM event WHERE run_id=? AND subsystem='Debug' AND feature='perf' AND type='window'"
                   " AND t>=? AND t<?", (run, t0, t1)).fetchall()
by = {}
bots = []
for t, p in rows:
    d = json.loads(p)
    by.setdefault(d["timer"], []).append(d)
    bots.append(d["bots"])
mins = (t1 - t0) / 60000.0
print(f"windows rows={len(rows)} minutes={mins:.1f} bots median={statistics.median(bots) if bots else 0}")
print("timer\twindows\tcalls_per_min\tacted_per_min\tmean_us\tp95_us_med\tp95_us_worst\tp99_us_med\tp99_us_worst\tmax_us\tcore_pct")
out = []
nwin = max((len(ws) for ws in by.values()), default=1)
for name, ws in by.items():
    calls = sum(w["calls"] for w in ws)
    total = sum(w["total_us"] for w in ws)
    out.append((sum(w["core_pct"] for w in ws) / nwin, name, len(ws), calls / mins, sum(w["acted"] for w in ws) / mins,
                total / calls if calls else 0, statistics.median(w["p95_us"] for w in ws), max(w["p95_us"] for w in ws),
                statistics.median(w["p99_us"] for w in ws), max(w["p99_us"] for w in ws), max(w["max_us"] for w in ws)))
for c, name, n, cpm, apm, mean, p95m, p95w, p99m, p99w, mx in sorted(out, reverse=True):
    print(f"{name}\t{n}\t{cpm:.0f}\t{apm:.0f}\t{mean:.2f}\t{p95m}\t{p95w}\t{p99m}\t{p99w}\t{mx}\t{c:.3f}")
