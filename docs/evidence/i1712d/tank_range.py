#!/usr/bin/env python3
"""Per roster suffix on The Twin Fangs: each tank's time held per twin and time out of the twin's melee range, and the
twins' Concentrated Spittle / Clotted Bolt casts by victim.

usage: tank_range.py <bots-events.sqlite> <Server.log> <suffix> [<suffix> ...]
The tanks are the reference roster's finder tanks Vlaetheik and Dalith (spelled with the suffix). A tank's twin at a moment is
the twin it last swung at in melee. The twin's position is where the roster's bots last saw it (posture geometry rows:
a Death Grip moves a twin), else its spawn point. Out of range = farther than 1.5 + 28 + 4/3 = 30.8 yd from it.
The window is the roster's first to last damage on a twin.
"""
import json
import math
import re
import sqlite3
import sys
from collections import Counter

VEX, ITH = 257361, 257368
SPAWN = {VEX: (691.6, -16.2), ITH: (691.3, 15.9)}
NAME = {VEX: "Vexhul", ITH: "Ithraz"}
MELEE_YD = 1.5 + 28.0 + 4.0 / 3.0
TANKS = ("Vlaetheik", "Dalith")
LANCE = re.compile(r"\[3421 t=([0-9.]+)s i(\d+)\] (Vexhul|Ithraz) \(\d+\) casts (?:1295107 Concentrated Spittle|1295115 Clotted Bolt) on (\w+)")


def spelled(base, suffix):
    return base + suffix if len(base + suffix) <= 12 else base[:12 - len(suffix)] + suffix


def main():
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    lances = [m.groups() for m in map(LANCE.search, open(sys.argv[2], errors="replace")) if m]
    for suffix in sys.argv[3:]:
        win = db.execute(
            "SELECT min(e.t), max(e.t) FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Combat' AND e.feature='damage' "
            "AND e.type='done' AND e.map=3004 AND b.name LIKE ? AND (e.payload LIKE '%\"target_entry\":257361%' OR e.payload LIKE '%\"target_entry\":257368%')",
            (f"%{suffix}",)).fetchone()
        if not win[0]:
            print(f"{suffix}: no twin damage")
            continue
        t0, t1 = win
        geo = db.execute(
            "SELECT e.t, json_extract(e.payload,'$.target'), json_extract(e.payload,'$.target_x'), json_extract(e.payload,'$.target_y') "
            "FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name LIKE ? AND e.subsystem='Combat' AND e.feature='spacing' AND e.type='posture' "
            "AND json_extract(e.payload,'$.what')='geometry' AND json_extract(e.payload,'$.target') IN ('Vexhul','Ithraz') AND e.t BETWEEN ? AND ? ORDER BY e.t",
            (f"%{suffix}", t0, t1)).fetchall()
        moved = {k: set() for k in (VEX, ITH)}
        print(f"== roster {suffix}: window {(t1 - t0) / 1000:.1f} s")
        for tank in TANKS:
            name = spelled(tank, suffix)
            rows = db.execute(
                "SELECT e.t, e.x, e.y, e.subsystem, e.feature, e.type, e.payload FROM event e JOIN bot b ON b.guid=e.guid "
                "WHERE b.name=? AND e.t BETWEEN ? AND ? ORDER BY e.t", (name, t0, t1)).fetchall()
            current, last, gi = None, None, 0
            pos = dict(SPAWN)
            out = {VEX: 0.0, ITH: 0.0}
            held = {VEX: 0.0, ITH: 0.0}
            for t, x, y, sub, feat, typ, payload in rows:
                while gi < len(geo) and geo[gi][0] <= t:
                    k = VEX if geo[gi][1] == "Vexhul" else ITH
                    pos[k] = (geo[gi][2], geo[gi][3])
                    if math.hypot(pos[k][0] - SPAWN[k][0], pos[k][1] - SPAWN[k][1]) > 2.0:
                        moved[k].add((round(pos[k][0]), round(pos[k][1])))
                    gi += 1
                if sub == "Combat" and feat == "damage" and typ == "done":
                    p = json.loads(payload)
                    if p.get("kind") == "melee" and p.get("target_entry") in (VEX, ITH):
                        current = p["target_entry"]
                if x is None:
                    continue
                if last and last[2] is not None:
                    dt = (t - last[0]) / 1000.0
                    if dt < 5.0:
                        held[last[2]] += dt
                        if math.hypot(last[1][0] - pos[last[2]][0], last[1][1] - pos[last[2]][1]) > MELEE_YD:
                            out[last[2]] += dt
                last = (t, (x, y), current)
            parts = [f"{NAME[k]} held {held[k]:.0f} s, out of range {out[k]:.1f} s" for k in (VEX, ITH) if held[k] > 0]
            print(f"   {name:14} " + ("; ".join(parts) if parts else "no melee on a twin"))
        for k in (VEX, ITH):
            if moved[k]:
                print(f"   {NAME[k]} seen away from its spawn at {sorted(moved[k])[:4]}")
        c = Counter((boss, victim) for _, _, boss, victim in lances if victim.endswith(suffix))
        print("   lances: " + (", ".join(f"{b}->{v} {n}" for (b, v), n in sorted(c.items())) or "none"))


if __name__ == "__main__":
    main()
