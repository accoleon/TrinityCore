#!/usr/bin/env python3
"""Item 1184: the BOTPERF approach_plan / approach_plan_full windows with the bots approaching in each window.

usage: perf.py <events.sqlite> <since_ms>
approaching = distinct bots with a `Combat.target.decision` in situation `approach` inside the window.
"""
import json, sqlite3, sys

db = sqlite3.connect(sys.argv[1])
since = int(sys.argv[2])
rows = db.execute("select t, payload from event where subsystem='Debug' and feature='perf' and type='window' and t>=? "
                  "and json_extract(payload,'$.timer') in ('approach_plan','approach_plan_full') order by t", (since,)).fetchall()
for t, p in rows:
    d = json.loads(p)
    w = d["window_s"] * 1000
    n = db.execute("select count(distinct guid) from event where subsystem='Combat' and feature='target' and type='decision' "
                   "and json_extract(payload,'$.situation')='approach' and t between ? and ?", (t - w, t)).fetchone()[0]
    full = d["timer"] == "approach_plan_full"
    per_bot_s = d["total_us"] / max(1, n) / d["window_s"]
    print(f"{t} {d['timer']:<19} approaching={n} calls={d['calls']} acted={d['acted']} mean_us={d['mean_us']:.0f} "
          f"p95_us={d['p95_us']} max_us={d['max_us']} core_pct={d['core_pct']:.4f} us_per_bot_s={per_bot_s:.1f}"
          + (f" us_per_full_plan={d['total_us'] / max(1, d['calls']):.0f}" if full else ""))
