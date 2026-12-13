#!/usr/bin/env python3
"""Per-spell damage and rotation casts of one bot over a window from its first damage hit after T0."""
import sqlite3, sys, json, collections
db, name, t0 = sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 0
win = int(sys.argv[4]) if len(sys.argv) > 4 else 60000
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
guid = c.execute("SELECT guid FROM bot WHERE name=? ORDER BY rowid DESC LIMIT 1", (name,)).fetchone()[0]
first = c.execute("SELECT MIN(t) FROM event WHERE guid=? AND subsystem='Combat' AND feature='damage' AND type='done' AND t>=?", (guid, t0)).fetchone()[0]
if first is None: print("no damage"); sys.exit(1)
end = first + win
dmg = collections.Counter(); hits = collections.Counter()
for (p,) in c.execute("SELECT payload FROM event WHERE guid=? AND subsystem='Combat' AND feature='damage' AND type='done' AND t>=? AND t<?", (guid, first, end)):
    d = json.loads(p); dmg[d.get("spell", 0)] += d.get("amount", d.get("damage", 0)); hits[d.get("spell", 0)] += 1
casts = collections.Counter()
for (p,) in c.execute("SELECT payload FROM event WHERE guid=? AND subsystem='Combat' AND feature='rotation' AND type IN ('cast_verified','cast_unverified') AND t>=? AND t<?", (guid, first, end)):
    d = json.loads(p); casts[d.get("spell")] += 1
tot = sum(dmg.values())
print(f"bot {name} guid {guid} window {first}-{end} ({win//1000}s)")
print("rotation casts", " ".join(f"{k}:{v}" for k, v in casts.most_common()))
print(f"total {tot} per s {tot*1000//win}")
for s, a in dmg.most_common():
    print(f"{s:>10} {hits[s]:>5} {a:>10} {100*a/tot:5.1f}%")
