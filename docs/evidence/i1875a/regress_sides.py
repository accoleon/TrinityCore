#!/usr/bin/env python3
"""Questing regression over replicate slices: per slice and pooled per side, Guide.quest.turned_in, Guide.step.stuck,
Guide.step.failed (by its `then`), Pool.park.parked per hour over a time window.

usage: regress_sides.py <side>=<sqlite>@<from_epoch_ms>:<to_epoch_ms>[,...] ...
Each sqlite's newest run_id is read, over its own window (the replicates were staged at different times). The turn-in bots are the questing-mixed bots that turned in at least one quest.
"""
import json
import sqlite3
import sys

KINDS = (("Guide", "quest", "turned_in"), ("Guide", "quest", "accepted"), ("Guide", "step", "stuck"), ("Pool", "park", "parked"))
print("side\tslice\tturned_in/h\tturnin_bots\taccepted/h\tstuck/h\tparked/h\tfailed_stop\tfailed_relog")
pooled = {}
hours_by_side = {}
for arg in sys.argv[1:]:
    side, paths = arg.split("=", 1)
    for spec in paths.split(","):
        path, window = spec.split("@")
        t0, t1 = (int(v) for v in window.split(":"))
        hours = (t1 - t0) / 3600000.0
        hours_by_side[side] = hours
        con = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
        run = con.execute("SELECT max(run_id) FROM event").fetchone()[0]
        row = []
        bots = 0
        for k in KINDS:
            n, b = con.execute("SELECT count(*), count(DISTINCT guid) FROM event WHERE run_id=? AND subsystem=? AND feature=?"
                               " AND type=? AND t>=? AND t<?", (run, *k, t0, t1)).fetchone()
            row.append(n)
            if k[2] == "turned_in":
                bots = b
        fails = {"stop": 0, "relog": 0}
        for (p,) in con.execute("SELECT payload FROM event WHERE run_id=? AND subsystem='Guide' AND feature='step' AND type='failed'"
                                " AND t>=? AND t<?", (run, t0, t1)):
            then = json.loads(p).get("then", "")
            fails[then] = fails.get(then, 0) + 1
        acc = pooled.setdefault(side, [0, 0, 0, 0, 0, 0, 0, 0])
        for i, v in enumerate(row + [bots, fails["stop"], fails["relog"]]):
            acc[i] += v
        acc[7] += 1
        name = path.split("/stacks/active/")[-1].split("/")[0]
        print(f"{side}\t{name}\t{row[0] / hours:.0f}\t{bots}\t{row[1] / hours:.0f}\t{row[2] / hours:.0f}\t{row[3] / hours:.0f}"
              f"\t{fails['stop']}\t{fails['relog']}")
print()
print("side\tslices\tturned_in/h per slice\taccepted/h per slice\tstuck/h per slice\tparked/h per slice")
for side, a in pooled.items():
    n = a[7]
    hours = hours_by_side[side]
    print(f"{side}\t{n}\t{a[0] / hours / n:.0f}\t{a[1] / hours / n:.0f}\t{a[2] / hours / n:.1f}\t{a[3] / hours / n:.1f}")
