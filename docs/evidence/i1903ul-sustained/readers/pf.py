"""Flowing Elements' charges by whether Purging Flames was held as the Lava Burst went: one or two charges a press. pf.py DB"""
from base import *
spec = 'Shaman-Elemental'; d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); A = C.Counter()
for s in ours(sys.argv[1]):
    g = next(g for g, m in s.mem.items() if mc.SPEC_NAMES.get(m[0]) == spec)
    q = lambda a: d.execute('select t,what from member_aura where guid=? and spell=? and run_id=? order by t,rowid', (g, a, s.run)).fetchall()
    fe, pf = q(1300219), q(1259491); lv = [s.st + c[0] * 1000 for c in s.casts if c[1] == spec and SPELLS.name(c[2]) == 'Lava Burst']; ap = None; gone = [t for t, w in fe if w in (1, 2)]
    for i, (t, w) in enumerate(fe):
        if w != 1: continue
        held = bool([1 for x in pf if x[0] < t - 20 and x[1] != 2 and not [1 for y in pf if x[0] < y[0] < t - 20 and y[1] == 2]]); two = i + 1 < len(fe) and fe[i + 1][1] == 2 and fe[i + 1][0] - t < 50
        A['Lava Burst' if any(abs(x - t) < 120 for x in lv) else 'other', 'Purging Flames held' if held else 'not held', 'both charges' if two else 'one charge'] += 1
for k, v in sorted(A.items()): print(' / '.join(k), v)
