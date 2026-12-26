"""Every charge of Flowing Elements 1300219 that goes: does an Overcharge! 1300222 come with it, was one still unspent, which cast took it. charge.py DB"""
from base import *
import json
spec = 'Shaman-Elemental'; d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); A = C.Counter(); X = []; H = C.Counter()
for s in ours(sys.argv[1]):
    g = next(g for g, m in s.mem.items() if mc.SPEC_NAMES.get(m[0]) == spec)
    q = lambda a: d.execute('select t,what,stacks,duration_ms from member_aura where guid=? and spell=? and run_id=? order by t,rowid', (g, a, s.run)).fetchall()
    fe, oc = q(1300219), q(1300222); casts = [(t, ty, SPELLS.name(json.loads(p).get('spell', 0))) for t, ty, p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') order by t", (s.run, g))]
    for i, (t, w, st_, du) in enumerate(fe):
        if w not in (1, 2): continue
        gain = any(x[1] == 0 and abs(x[0] - t) < 200 for x in oc); before = [x for x in oc if x[0] < t - 30]; held = bool(before) and before[-1][1] != 2
        on = [x for x in fe[:i] if x[1] == 0][-1:]; age = (t - on[0][0]) / 1000 if on else -1
        k = 'gain' if gain else 'no gain, one held' if held else 'no gain, none held, expired' if age > 19.3 else 'no gain, none held'
        A[k, 'first' if w == 1 else 'last'] += 1
        if k == 'no gain, none held': X.append((s.name, round((t - s.st) / 1000, 2), w, round(age, 1), [(round((c[0] - t) / 1000, 2), c[2]) for c in casts if t - 2600 < c[0] < t + 900], [(round((x[0] - t) / 1000, 2), x[1]) for x in oc if abs(x[0] - t) < 3000]))
        H[k, next((c[2] for c in reversed(casts) if t - 2500 < c[0] < t + 60 and c[2] in ('Lava Burst', 'Lightning Bolt', 'Chain Lightning')), '?')] += 1
n = len(ours(sys.argv[1])); print({' '.join(k): round(v / n, 1) for k, v in A.items()}); print({' / '.join(k): round(v / n, 1) for k, v in H.most_common()})
for x in X[:24]: print(*x)
