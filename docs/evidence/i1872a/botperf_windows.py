#!/usr/bin/env python3
"""Every BOTPERF window (Debug.perf.window row) of a bots-events.sqlite in a time window, one TSV line per timer per window.

usage: botperf_windows.py <sqlite> <run_id> <from_epoch_ms> <to_epoch_ms> [timer-prefix ...]
"""
import json, sqlite3, sys

db, run, t0, t1 = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
prefixes = tuple(sys.argv[5:])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
print("t_ms\ttimer\tbots\tcalls\tacted\tmean_us\tp95_us\tp99_us\tmax_us\tcore_pct")
for t, p in con.execute("SELECT t, payload FROM event WHERE run_id=? AND subsystem='Debug' AND feature='perf' AND type='window'"
                        " AND t>=? AND t<? ORDER BY t", (run, t0, t1)):
    d = json.loads(p)
    if prefixes and not d["timer"].startswith(prefixes):
        continue
    print(f"{t}\t{d['timer']}\t{d['bots']}\t{d['calls']}\t{d['acted']}\t{d['mean_us']:.2f}\t{d['p95_us']}\t{d['p99_us']}\t{d['max_us']}\t{d['core_pct']:.3f}")
