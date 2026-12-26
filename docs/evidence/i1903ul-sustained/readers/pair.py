"""The time between the two charges of one Flowing Elements 1300219, and the casts around a pair that goes within 0.3 s. pair.py DB"""
from base import *
import json
spec = 'Shaman-Elemental'; d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); A = C.Counter(); X = []; K = C.Counter()
for s in ours(sys.argv[1]):
    g = next(g for g, m in s.mem.items() if mc.SPEC_NAMES.get(m[0]) == spec)
    fe = d.execute('select t,what from member_aura where guid=? and spell=1300219 and run_id=? order by t,rowid', (g, s.run)).fetchall()
    casts = [(t, SPELLS.name(json.loads(p).get('spell', 0)), ty) for t, ty, p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') order by t", (s.run, g))]
    pf = d.execute('select t,what from member_aura where guid=? and spell=1259491 and run_id=? order by t,rowid', (g, s.run)).fetchall()
    dm = [(x[0], SPELLS.name(x[2]), x[2]) for x in s.dmg if x[1] == spec]
    for (a, w), (b_, v) in zip(fe, fe[1:]):
        if w == 1 and v == 2:
            k = (b_ - a) / 1000; A['0-0.05' if k <= .05 else '-0.3' if k <= .3 else '-1' if k <= 1 else '-2' if k <= 2 else '-4' if k <= 4 else 'more'] += 1
            if k <= .3:
                near = [c for c in casts if a - 2300 <= c[0] <= b_ + 300]; T0 = (a - s.st) / 1000
                K[tuple(sorted({c[1] for c in near if abs(c[0] - a) < 250}))] += 1
                X.append((s.name, round(T0, 2), round(k, 3), [(round((c[0] - a) / 1000, 2), c[1]) for c in near], 'Purging', [(round((x[0] - a) / 1000, 2), x[1]) for x in pf if abs(x[0] - a) < 1500], 'dmg', C.Counter((round(x[0] - T0, 1), x[1], x[2]) for x in dm if -.1 <= x[0] - T0 <= 1.2 and 'Lava' in x[1]).most_common(6)))
print(dict(A)); print(K.most_common(12))
for x in X[:16]: print(*x)
