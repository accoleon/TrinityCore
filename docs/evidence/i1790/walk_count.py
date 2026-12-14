"""Per ranged damage dealer: encounter walks over 10 yd (stand_walk dest_yd, soak and hazard-escape legs), the idle-gap
seconds that start within 1.5 s of such a walk, and the movement abilities used (Combat.encounter.move_ability).

usage: python3 -I walk_count.py <bots-events.sqlite> [--enc N,...]
"""
import collections
import json
import sqlite3
import sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
only = {int(x) for x in sys.argv[sys.argv.index('--enc') + 1].split(',')} if '--enc' in sys.argv else None
R = "role='dps' and class in (8,5,7,11) and spec not in (263,103)"
encs = {r[0]: (r[1], r[2]) for r in db.execute("select id,opened_ms,ended_ms from encounter")}
print("enc name          class walks>10yd  gap_s_after_walks  abilities_used (spell:ok/refused)")
tot = collections.defaultdict(lambda: [0, 0.0, collections.Counter()])
for e, g, nm, cls in db.execute(f"select encounter,guid,name,class from encounter_player where {R} order by encounter,name").fetchall():
    if only and e not in only:
        continue
    a, b = encs[e]
    walks = []
    for t, pl in db.execute("select t,payload from event where guid=? and t between ? and ? and type='stand_walk'", (g, a, b)):
        if json.loads(pl).get('dest_yd', 0) > 10:
            walks.append(t)
    for t, pl in db.execute("select t,payload from event where guid=? and t between ? and ? and type='leg'"
                            " and json_extract(payload,'$.caller')='hazard'", (g, a, b)):
        pass
    for (t,) in db.execute("select t from event where guid=? and t between ? and ? and type='soak' and json_extract(payload,'$.distance')>10", (g, a, b)):
        walks.append(t)
    secs = 0.0
    for (p,) in db.execute("select payload from event where guid=? and type='idle_gap' and t between ? and ?", (g, a, b + 2000)):
        p = json.loads(p)
        if any(p['from_t'] - 1500 <= w <= p['to_t'] for w in walks):
            secs += p['gap_ms'] / 1000
    used = collections.Counter()
    for (pl,) in db.execute("select payload from event where guid=? and t between ? and ? and type='move_ability'", (g, a, b)):
        pl = json.loads(pl)
        used[f"{pl['name']}:{pl['result']}"] += 1
    print(f"{e:3d} {nm:13s} {cls:5d} {len(walks):9d} {secs:18.1f}  {dict(used)}")
    tot[cls][0] += len(walks)
    tot[cls][1] += secs
    tot[cls][2].update(used)
print("\nper class: walks, gap seconds after walks, abilities used")
for cls, (n, s, u) in sorted(tot.items()):
    print(f"  class {cls}: {n} walks, {s:.1f} s, {dict(u)}")
