#!/usr/bin/env python3
"""Moves per minute of ranged and healer bots in one pull, measured as retail-positions.py measures retail: a move is
two consecutive verified casts (cast_verified events, the caster's position) of one bot more than 3 yd apart; also the
median distance of those casts from the Soulcoil Well centre (205.82, -0.18).
Usage: cast-moves.py SQLITE ROW [ROW ...]"""
import math, sqlite3, statistics, sys

WELL = (205.82, -0.18)
RANGED_SPECS = {253, 254, 62, 63, 64, 102, 1467, 1473, 258, 262, 265, 266, 267, 1480}
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for eid in map(int, sys.argv[2:]):
    o, e = db.execute("select opened_ms, ended_ms from encounter where id=?", (eid,)).fetchone()
    out = {"ranged": [], "healer": []}
    dist = {"ranged": [], "healer": []}
    for g, spec, role in db.execute("select guid, spec, role from encounter_player where encounter=?", (eid,)).fetchall():
        k = "healer" if role == "healer" else "ranged" if spec in RANGED_SPECS else None
        if not k:
            continue
        pts = db.execute("select x, y from event where guid=? and type='cast_verified' and t between ? and ? order by t", (g, o, e)).fetchall()
        moves = sum(1 for p, q in zip(pts, pts[1:]) if math.dist(p, q) > 3.0)
        out[k].append(moves / ((e - o) / 60000))
        if pts:
            dist[k].append(statistics.median(math.dist(p, WELL) for p in pts))
    print(f"row {eid}: " + "; ".join(f"{k} moves/min median {statistics.median(v):.1f} (n {len(v)}), distance from the well median {statistics.median(dist[k]):.1f} yd"
                                      for k, v in out.items() if v))
