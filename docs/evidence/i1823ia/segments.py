#!/usr/bin/env python3
"""Segment timings of a raid finder run from Nek'zali's death to The Twin Fangs pull, read from a slice's
bots-events.sqlite: every pull (Group.pull.pull pulling / cleared), each out-of-combat walk between a cleared pull
and the next pulling one, and in each walk the longest window in which the run's leader (the bot writing
Group.lead.regroup) moved less than STILL_YD - the stall.

usage: segments.py <bots-events.sqlite> [instance_id]
"""
import json
import math
import sqlite3
import sys

STILL_YD = 3.0


def main() -> int:
    path = sys.argv[1]
    inst = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    t0 = db.execute("SELECT ended_ms FROM encounter WHERE encounter_id=3470 AND result='kill' AND instance_id=? ORDER BY id LIMIT 1", (inst,)).fetchone()
    if not t0:
        print("no Nek'zali kill")
        return 1
    t0 = t0[0]
    t1 = db.execute("SELECT opened_ms FROM encounter WHERE encounter_id=3421 AND opened_ms>? AND instance_id=? ORDER BY id LIMIT 1", (t0, inst)).fetchone()
    t1 = t1[0] if t1 else None
    leader = db.execute("SELECT guid FROM event WHERE feature='lead' AND type='regroup' AND t>? AND json_extract(payload,'$.instance_id')=? GROUP BY guid "
                        "ORDER BY COUNT(*) DESC LIMIT 1", (t0, inst)).fetchone()[0]
    end = t1 or db.execute("SELECT MAX(t) FROM event").fetchone()[0]
    pulls = db.execute("SELECT t, payload FROM event WHERE subsystem='Group' AND feature='pull' AND type='pull' AND t BETWEEN ? AND ? "
                       "AND json_extract(payload,'$.instance_id')=? ORDER BY t", (t0, end, inst)).fetchall()
    pos = db.execute("SELECT t, x, y, z FROM event WHERE guid=? AND t BETWEEN ? AND ? AND x<>0 ORDER BY t", (leader, t0, end)).fetchall()

    def rel(t):
        return (t - t0) / 1000.0

    def longest_still(a, b):
        pts = [p for p in pos if a <= p[0] <= b]
        best = (0.0, a, a, None)
        i = 0
        for j in range(len(pts)):
            while math.dist(pts[i][1:], pts[j][1:]) > STILL_YD:
                i += 1
            d = (pts[j][0] - pts[i][0]) / 1000.0
            if d > best[0]:
                best = (d, pts[i][0], pts[j][0], pts[i][1:])
        return best

    print(f"t0 = Nek'zali death; Twin Fangs pull at {rel(t1):.1f} s" if t1 else "t0 = Nek'zali death; no Twin Fangs pull yet")
    print(f"{'walk from':>9} {'to':>7} {'secs':>6} {'longest still':>14}  at                      next pull")
    walk_from = t0
    worst = 0.0
    for t, payload in pulls:
        p = json.loads(payload)
        if p.get("result") == "cleared":
            walk_from = t
            continue
        if p.get("result") != "pulling" or walk_from is None:
            continue
        still = longest_still(walk_from, t)
        worst = max(worst, still[0])
        at = "" if still[3] is None else "(%.0f, %.0f, %.0f)" % still[3]
        print(f"{rel(walk_from):9.1f} {rel(t):7.1f} {rel(t) - rel(walk_from):6.1f} {still[0]:9.1f} s {rel(still[1]):6.1f}  {at:22}  {p.get('name')} (pull {p.get('pull_n')})")
        walk_from = None
    if t1 and walk_from is not None:
        still = longest_still(walk_from, t1)
        worst = max(worst, still[0])
        at = "" if still[3] is None else "(%.0f, %.0f, %.0f)" % still[3]
        print(f"{rel(walk_from):9.1f} {rel(t1):7.1f} {rel(t1) - rel(walk_from):6.1f} {still[0]:9.1f} s {rel(still[1]):6.1f}  {at:22}  The Twin Fangs")
    print(f"worst leader stall out of combat: {worst:.1f} s")
    return 0


if __name__ == "__main__":
    sys.exit(main())
