"""first_touch.py PKL.. - for each swing by a creature the tank had not struck: its engaged row (victim, seconds before the swing), who struck it first with which spell, the tank's distance, the tank's last strike of anything, the member's casts in the 5 s before"""
import collections as C, pickle, sys, math
from first import *; from cause import cases
for f in sys.argv[1:]:
    for tag, R in waves(f):
        A = C.Counter()
        for r in R:
            ev = r['ev']; cls = r['cls']; tank = next((n for n, k in cls.items() if k in TANKS), '')
            for c in cases(r):
                if c['c'] != 'no tank hit' or c['hit'] < 1e5: continue
                t = c['t']; full = next(x[2] for x in ev['taken'] if x[2].endswith(c['g']) and abs(x[0] - t) < .06); mem = next(x[1] for x in ev['taken'] if x[2] == full and abs(x[0] - t) < .06)
                en = [(s, SPEC.get(cls.get(d.get('victim')), d.get('victim'))) for s, n, d in ev.get('engaged', []) if d['guid'] == full and s <= t + 1]; h = [x for x in ev['done'] if x[2] == full and x[0] <= t]
                a = en[-1] if en else (0, '?'); fh = (SPEC.get(cls[h[0][1]]), h[0][4], round(t - h[0][0], 1)) if h else ('-', 0, 0)
                tl = [x for x in ev['done'] if x[1] == tank and t - 6 < x[0] <= t]; cs = [x[2] for x in ev['cast'] if x[1] == mem and t - 4 < x[0] <= t]
                kill = [x[0] for x in ev['done'] if x[7] and t - 15 < x[0] < t]; nfight = len({x[2] for x in ev['done'] if t - 3 < x[0] <= t})
                A[(fh[0] == c['m'], a[1] == c['m'], bool(tl))] += 1
                print(c['p'], c['t'], c['m'], c['e'], c['g'], f"hp{c['hp']} fd{int(c['fd'])} engaged {a[1]} {t-a[0]:.1f}s before; first struck by {fh}; tank yd {c['yd']} strikes6s {len(tl)} last {t-tl[-1][0] if tl else -1:.1f}; fighting {nfight}; casts {cs}; prev {c['prev']}")
        print(tag, 'first struck by victim / engaged on victim / tank striking', A.most_common())
