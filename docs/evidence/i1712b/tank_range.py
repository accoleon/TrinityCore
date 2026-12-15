#!/usr/bin/env python3
"""Per roster suffix on The Twin Fangs: each tank's time out of melee range of the twin it tanks.

usage: tank_range.py <bots-events.sqlite> <suffix> [<suffix> ...]
A tank's twin at a moment is the twin it last swung at (its melee Combat.damage.done rows). Its position is every event
row of the bot that carries x, y; the time between two rows counts toward the earlier row's distance. Out of range =
farther than the melee range of a player (combat reach 1.5) to a twin (combat reach 28): 1.5 + 28 + 4/3 = 30.8 yd.
The window is the roster's first to last damage on a twin.
"""
import json
import math
import sqlite3
import sys

VEX, ITH = 257361, 257368
POS = {VEX: (691.6, -16.2), ITH: (691.3, 15.9)}
NAME = {VEX: "Vexhul", ITH: "Ithraz"}
MELEE_YD = 1.5 + 28.0 + 4.0 / 3.0
TANKS = ("Vlamae", "Motreidias")


def main():
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    for suffix in sys.argv[2:]:
        win = db.execute(
            "SELECT min(e.t), max(e.t) FROM event e JOIN bot b ON b.guid=e.guid WHERE e.subsystem='Combat' AND e.feature='damage' "
            "AND e.type='done' AND e.map=3004 AND b.name LIKE ? AND (e.payload LIKE '%\"target_entry\":257361%' OR e.payload LIKE '%\"target_entry\":257368%')",
            (f"%{suffix}",)).fetchone()
        if not win[0]:
            print(f"{suffix}: no twin damage")
            continue
        t0, t1 = win
        print(f"== roster {suffix}: window {(t1 - t0) / 1000:.1f} s")
        for tank in TANKS:
            name = tank + suffix if len(tank + suffix) <= 12 else (tank[:12 - len(suffix)] + suffix)
            rows = db.execute(
                "SELECT e.t, e.x, e.y, e.subsystem, e.feature, e.type, e.payload FROM event e JOIN bot b ON b.guid=e.guid "
                "WHERE b.name=? AND e.t BETWEEN ? AND ? ORDER BY e.t", (name, t0, t1)).fetchall()
            current = None
            out = {VEX: 0.0, ITH: 0.0}
            held = {VEX: 0.0, ITH: 0.0}
            last = None
            for t, x, y, sub, feat, typ, payload in rows:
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
                        if math.hypot(last[1][0] - POS[last[2]][0], last[1][1] - POS[last[2]][1]) > MELEE_YD:
                            out[last[2]] += dt
                last = (t, (x, y), current)
            parts = [f"{NAME[k]} held {held[k]:.0f} s, out of range {out[k]:.1f} s" for k in (VEX, ITH) if held[k] > 0]
            print(f"   {name:14} " + ("; ".join(parts) if parts else "no melee on a twin"))


if __name__ == "__main__":
    main()
