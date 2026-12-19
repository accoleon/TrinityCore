#!/usr/bin/env python3
"""Questing regression per arm: Guide.quest.turned_in, accepted, Guide.step.stuck, Pool.park.parked per hour over a window of one run_id.

usage: regress_runs.py <label>=<sqlite>#<run_id>@<from_epoch_ms>:<to_epoch_ms> ...
turnin_bots = distinct bots that turned in a quest in the window.
"""
import sqlite3, sys

KINDS = (("Guide", "quest", "turned_in"), ("Guide", "quest", "accepted"), ("Guide", "step", "stuck"), ("Pool", "park", "parked"))
print("arm\trun_id\twindow_min\tturned_in/h\tturnin_bots\taccepted/h\tstuck/h\tparked/h")
for arg in sys.argv[1:]:
    label, spec = arg.split("=", 1)
    path, rest = spec.split("#")
    run, window = rest.split("@")
    t0, t1 = (int(v) for v in window.split(":"))
    hours = (t1 - t0) / 3600000.0
    con = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    row, bots = [], 0
    for k in KINDS:
        n, b = con.execute("SELECT count(*), count(DISTINCT guid) FROM event WHERE run_id=? AND subsystem=? AND feature=? AND type=? AND t>=? AND t<?",
                           (int(run), *k, t0, t1)).fetchone()
        row.append(n)
        if k[2] == "turned_in":
            bots = b
    print(f"{label}\t{run}\t{(t1 - t0) / 60000:.0f}\t{row[0] / hours:.0f}\t{bots}\t{row[1] / hours:.0f}\t{row[2] / hours:.1f}\t{row[3] / hours:.1f}")
