#!/usr/bin/env python3
"""Per-ability casts, rage spent and rage gained of one bot within one encounter (bots-events.sqlite)."""
import json, sqlite3, sys
from collections import defaultdict

db, enc, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
spells = [int(s) for s in sys.argv[4].split(",")] if len(sys.argv) > 4 else None
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
o, e = c.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
minutes = (e - o) / 60000.0
guid = c.execute("select guid from bot where name=?", (name,)).fetchone()[0]
casts, spend, spent, gain = defaultdict(int), defaultdict(int), defaultdict(int), defaultdict(int)
for t, typ, g, p in c.execute(
        "select t, type, guid, payload from event where t between ? and ? and type in ('cast_verified','spend','energize','periodic_energize')",
        (o, e)):
    d = json.loads(p)
    s = d.get("spell")
    if typ == "cast_verified":
        if g == guid:
            casts[s] += 1
    elif d.get("caster") == name and d.get("power") == 1:
        if typ == "spend":
            spend[s] += 1
            spent[s] += d["change"]
        else:
            gain[s] += d["change"]
print(f"{name} encounter {enc}: {e - o} ms ({minutes:.2f} min)")
print(f"{'spell':>8} {'casts':>6} {'/min':>6} {'paid':>5} {'rage_spent':>10} {'rage_gained':>11}")
keys = spells or sorted(set(casts) | set(spend) | set(gain), key=lambda k: -casts.get(k, 0))
for s in keys:
    print(f"{s:>8} {casts[s]:>6} {casts[s] / minutes:>6.2f} {spend[s]:>5} {spent[s] / 10:>10.0f} {gain[s] / 10:>11.0f}")
print(f"total rage gained {sum(gain.values()) / 10:.0f} ({sum(gain.values()) / 10 / minutes:.0f}/min), spent {sum(spent.values()) / 10:.0f}")
