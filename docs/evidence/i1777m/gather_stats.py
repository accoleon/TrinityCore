#!/usr/bin/env python3
"""Per chained-pull gather: its length, the tank's lowest health inside it, and the members' damage done inside it.

Gather window: a `Group.pull.chain` row with result `begin` to the next chain row of the same group whose result is not
`begin`/`skip`. Tank: the group member that wrote the `begin` row (the puller). Lowest health: the smallest hp/max_hp of
the tank's `Combat.damage.taken` rows in the window, and the end row's `tank_hp_pct` (the lower of the two). Members'
damage: `Combat.damage.done` rows of the group's other members in the window.

Usage: gather_stats.py <bots-events.sqlite> <since ms> [<until ms>]"""
import json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
since = int(sys.argv[2])
until = int(sys.argv[3]) if len(sys.argv) > 3 else 1 << 62

rows = db.execute("select t, guid, payload from event where subsystem='Group' and feature='pull' and type='chain' "
                  "and t>=? and t<? order by t", (since, until)).fetchall()
members = {}
for t, guid, payload in db.execute("select t, guid, payload from event where subsystem='Group' and t>=? and t<? and guid is not null "
                                   "and payload like '%\"group\"%'", (since, until)):
    g = json.loads(payload).get("group")
    if g:
        members.setdefault(g, set()).add(guid)

open_ = {}
out = []
for t, guid, payload in rows:
    p = json.loads(payload)
    g = p["group"]
    if p["result"] == "begin":
        open_[g] = (t, guid, p)
    elif p["result"] in ("skip", "nothing_to_gather", "target"):
        continue
    elif g in open_:
        t0, tank, b = open_.pop(g)
        low = p.get("tank_hp_pct", 100.0)
        for (pl,) in db.execute("select payload from event where subsystem='Combat' and feature='damage' and type='taken' "
                                "and guid=? and t>=? and t<=?", (tank, t0, t)):
            q = json.loads(pl)
            if q.get("max_hp"):
                low = min(low, 100.0 * q["hp"] / q["max_hp"])
        others = [m for m in members.get(g, ()) if m != tank]
        dmg = 0
        if others:
            qs = ",".join("?" * len(others))
            for (pl,) in db.execute(f"select payload from event where subsystem='Combat' and feature='damage' and type='done' "
                                    f"and guid in ({qs}) and t>=? and t<=?", (*others, t0, t)):
                dmg += json.loads(pl).get("amount", 0)
        out.append((g, b["chain"], p["result"], p.get("seconds", 0.0), low, dmg, p.get("stop_yd", -1), p.get("wait_yd", -1)))

print(f"{'group':24} {'chain':>5} {'end':>12} {'seconds':>7} {'tank_low%':>9} {'member_dmg':>11} {'stop_yd':>7} {'wait_yd':>7}")
for g, c, r, s, low, dmg, stop, wait in out:
    print(f"{g:24} {c:>5} {r:>12} {s:>7.1f} {low:>9.1f} {dmg:>11} {stop:>7.1f} {wait:>7.1f}")
