#!/usr/bin/env python3
"""dummies.py DB [RUN]: the summons of the staged bots at training dummies, last boot unless RUN is given: noncritical median, critical share, swing gap, enemies per strike;
Avenging Wrath on the paladin's hits; Blood Plague dealt by the Death Knight after its weapon left."""
import sqlite3, sys, json, statistics as S, collections as C
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2]) if len(sys.argv) > 2 else db.execute("select max(run_id) from event").fetchone()[0]
H = C.defaultdict(list); hit = C.defaultdict(list); names = {27893: 'Rune Weapon', 217228: 'Blood Beast', 26125: 'Risen Ghoul', 61056: 'Primal Earth Elemental'}
for t, p in db.execute("select t,payload from event where run_id=? and feature='metrics' and type='spellhit'", (run,)):
    d = json.loads(p); hit[d['caster_entry'], d['spell']].append((t, d['caster_guid'], d['amount'] + d['absorbed'] + d['blocked'], d['crit'], d.get('mods', '')))
for t, p in db.execute("select t,payload from event where run_id=? and feature='damage' and type='done'", (run,)):
    d = json.loads(p)
    if d.get('source_entry') in names: H[d['source_entry'], d.get('spell') or 0].append((t, d['target_guid'], d['amount'], d['crit']))
for (e, s), v in sorted(H.items()):
    n = [x[2] for x in v if not x[3]]; ts = sorted({x[0] for x in v}); g = [b - a for a, b in zip(ts, ts[1:]) if b - a < 4000]
    print(f"{names[e]:24s} {s:7d} hits {len(v):4d} noncrit median {S.median(n) if n else 0:7.0f} crit {sum(x[3] for x in v) / len(v) * 100:3.0f}% gap {S.median(g) if g else 0:5.0f} ms")
per = C.defaultdict(C.Counter)
for (e, s), v in hit.items():
    if e == 27893:
        c = C.Counter((t, g) for t, g, *_ in v)
        per[s].update(c.values())
print('enemies one weapon strikes at once', {s: dict(sorted(c.items())) for s, c in per.items()})
for s in (81297, 275773, 1241413, 25914):
    v = hit.get((0, s), [])
    for on in (True, False):
        w = [x for x in v if ('31884:' in x[4]) == on]
        if w: print(f"paladin {s} Avenging Wrath {'on ' if on else 'off'} hits {len(w):4d} noncrit median {S.median([x[2] for x in w if not x[3]] or [0]):7.0f} crit {sum(x[3] for x in w) / len(w) * 100:3.0f}%")
for t, p in db.execute("select t,payload from event where run_id=? and type='spellhit' and payload like '%\"spell\":434574%' limit 3", (run,)): print(p)
