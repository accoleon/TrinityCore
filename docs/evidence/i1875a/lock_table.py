#!/usr/bin/env python3
"""Per-lock table from the BotPerf lock_*_wait / lock_*_held windows of a bots-events.sqlite.

usage: lock_table.py <sqlite> <run_id> <from_epoch_ms> <to_epoch_ms>
The held timer's calls are the acquisitions (outermost holds), the wait timer's calls the contended ones (a
refused try_lock) and its time their wait. Columns: acquisitions/min, contended/min, contended %, mean wait per
contended acquisition, the median and worst window p99 of the contended waits (log2 bucket upper bounds), max wait,
wait core % (summed wait as % of one core), wait per acquisition (ns), wait as % of ai_update's time,
mean hold and the median window p99 hold, and the ai_update core %.
"""
import json, sqlite3, statistics, sys

db, run, t0, t1 = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = con.execute("SELECT t, payload FROM event WHERE run_id=? AND subsystem='Debug' AND feature='perf' AND type='window'"
                   " AND t>=? AND t<?", (run, t0, t1)).fetchall()
by = {}
for _, p in rows:
    d = json.loads(p)
    by.setdefault(d["timer"], []).append(d)
mins = (t1 - t0) / 60000.0
nwin = len(by.get("ai_update", [])) or 1
ai = by.get("ai_update", [])
ai_total = sum(w["total_us"] for w in ai)
ai_core = sum(w["core_pct"] for w in ai) / nwin
print(f"windows={nwin} minutes={mins:.1f} bots_median={statistics.median(w['bots'] for w in ai) if ai else 0} "
      f"ai_update calls/min={sum(w['calls'] for w in ai) / mins:.0f} mean_us={ai_total / max(1, sum(w['calls'] for w in ai)):.2f} core_pct={ai_core:.3f}")
print("lock\tacq_per_min\tcontended_per_min\tcontended_pct\twait_mean_us\twait_p99_med\twait_p99_worst\twait_max_us"
      "\twait_core_pct\twait_ns_per_acq\twait_pct_of_ai_update\theld_mean_us\theld_p99_med\theld_max_us")
locks = sorted({t[len("lock_"):-len("_held")] for t in by if t.startswith("lock_") and t.endswith("_held")})
out = []
for name in locks:
    held = by.get(f"lock_{name}_held", [])
    wait = by.get(f"lock_{name}_wait", [])
    acq = sum(w["calls"] for w in held)
    con_n = sum(w["calls"] for w in wait)
    wtot = sum(w["total_us"] for w in wait)
    htot = sum(w["total_us"] for w in held)
    wcore = sum(w["core_pct"] for w in wait) / nwin
    out.append((wcore, name, acq / mins, con_n / mins, 100.0 * con_n / acq if acq else 0.0, wtot / con_n if con_n else 0.0,
                statistics.median(w["p99_us"] for w in wait) if wait else 0, max((w["p99_us"] for w in wait), default=0),
                max((w["max_us"] for w in wait), default=0), wcore, 1000.0 * wtot / acq if acq else 0.0,
                100.0 * wtot / ai_total if ai_total else 0.0, htot / acq if acq else 0.0,
                statistics.median(w["p99_us"] for w in held) if held else 0, max((w["max_us"] for w in held), default=0)))
for o in sorted(out, reverse=True):
    print(f"{o[1]}\t{o[2]:.0f}\t{o[3]:.0f}\t{o[4]:.3f}\t{o[5]:.2f}\t{o[6]}\t{o[7]}\t{o[8]}\t{o[9]:.4f}\t{o[10]:.2f}\t{o[11]:.3f}"
          f"\t{o[12]:.3f}\t{o[13]}\t{o[14]}")
