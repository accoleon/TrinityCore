"""Elemental Blast and Lava Burst on both sides: per spell id the hits a cast, the damage of a non-critical and a critical hit, the critical share; for our own the Master of the Elements 260734 held at the cast. eb.py DB"""
from out import *
spec = 'Shaman-Elemental'; d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
def f(S, names):
    a = C.defaultdict(list)
    for s in S:
        o = seconds(s, spec)
        for x in s.dmg:
            if x[1] == spec and int(x[0]) in o and SPELLS.name(x[2]) in names: a[SPELLS.name(x[2]), x[2], x[6]].append(x[3])
    return a
NM = ('Elemental Blast', 'Elemental Blast Overload', 'Lava Burst', 'Lightning Bolt', 'Chain Lightning', 'Voltaic Blaze', 'Earthquake', 'Flame Shock'); A, B, Z = f([log('22980036')], NM), f(ours(sys.argv[1]), NM), f(logs(spec), NM)
m = lambda v: f'{len(v):5} {sum(v) / len(v) / 1e3:6.1f}' if v else '    0      -'
for q, i in sorted({k[:2] for k in set(A) | set(B) | set(Z)}):
    n = [len(X.get((q, i, False), [])) + len(X.get((q, i, True), [])) for X in (A, Z, B)]
    print(f'{q:24} {i:7} not critical', ' | '.join(m(X.get((q, i, False))) for X in (A, Z, B)), '  critical', ' | '.join(m(X.get((q, i, True))) for X in (A, Z, B)), ' share', ' '.join(f'{len(X.get((q, i, True), [])) / max(k, 1):.2f}' for X, k in zip((A, Z, B), n)))
g_ = C.Counter()
for s in ours(sys.argv[1]):
    g = next(g for g, p in s.mem.items() if mc.SPEC_NAMES.get(p[0]) == spec); o = seconds(s, spec)
    mo = d.execute('select t,what from member_aura where guid=? and spell=260734 and run_id=? order by t', (g, s.run)).fetchall()
    for c in s.casts:
        if c[1] == spec and int(c[0]) in o and SPELLS.name(c[2]) in ('Elemental Blast', 'Earthquake', 'Lightning Bolt', 'Chain Lightning'):
            r = [w for t, w in mo if t < s.st + c[0] * 1000 - 250]; g_[SPELLS.name(c[2]), 'held' if r and r[-1] != 2 else 'not'] += 1
print('ours, Master of the Elements a quarter second before the cast row', dict(g_))
