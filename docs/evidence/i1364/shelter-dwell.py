#!/usr/bin/env python3
"""Per party: the shelter orders the tank stood at in turn, each with its first arrive, the wind cycles it spanned
(first arrive cycle to the cycle of the leave that moved on to a higher order) and its leaves by kind (a pull leaves
to fight a pack and comes back to the same order; a walk moves on).

usage: shelter-dwell.py EVENTS.sqlite T0_MS
"""
import json
import sqlite3
import sys

db = sqlite3.connect(sys.argv[1])
t0 = int(sys.argv[2])
rows = db.execute(
    "SELECT substr(b.name,2,1), e.t, e.type, e.payload FROM event e JOIN bot b USING(guid) "
    "WHERE e.t >= ? AND e.subsystem='Dungeon' AND e.feature='shelter' AND e.type IN ('arrive','leave') AND b.name LIKE 'Q_tank' "
    "ORDER BY 1, e.t", (t0,)).fetchall()
engage = dict(db.execute(
    "SELECT substr(b.name,2,1), min(e.t) FROM event e JOIN bot b USING(guid) WHERE e.t >= ? AND e.feature='rotation' "
    "AND e.type='engage' AND json_extract(e.payload,'$.entry')=244100 GROUP BY 1", (t0,)).fetchall())
parties = {}
for party, t, kind, payload in rows:
    parties.setdefault(party, []).append((t, kind, json.loads(payload)))
print("party order first_arrive_ms cycles_spanned leaves(kind:to_order) moved_on_ms")
for party, events in sorted(parties.items()):
    stays = []
    cur = None
    for t, kind, p in events:
        if kind == "arrive":
            order = p.get("order")
            if cur is None or order > cur["order"]:
                cur = {"order": order, "arrive": t, "c0": p.get("cycle"), "c1": p.get("cycle"), "leaves": [], "moved": None}
                stays.append(cur)
            else:
                cur["c1"] = max(cur["c1"], p.get("cycle"))
        elif cur is not None:
            cur["leaves"].append(f"{p.get('kind')}:{p.get('to_order')}")
            cur["c1"] = max(cur["c1"], p.get("cycle"))
            if p.get("to_order", 0) > cur["order"] and cur["moved"] is None:
                cur["moved"] = t
    worst = 0
    for s in stays:
        span = s["c1"] - s["c0"] + 1
        worst = max(worst, span)
        print(party, s["order"], s["arrive"], span, ",".join(s["leaves"]) or "-", s["moved"] or "-")
    print(f"{party}: {len(stays)} shelters, most cycles at one shelter {worst}, first Sentinel of Winter engage {engage.get(party, 'none')}")
