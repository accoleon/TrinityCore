"""calib.py: the chance of a first death over the creatures met against what happened, by the number of creatures met, first and later gathers apart: before (no enrage in the projection) and with it (the removals at the first stack, as the recorded builds used them)."""
import sys
from projlib import *
def cls(n): return '1-8' if n <= 8 else '9-12' if n <= 12 else '13+'
def table(f_, sets):
    R = []
    for f in F:
        if f['set'] in sets and met(f): R.append((f_(f), died(f) is not None, cls(len(met(f))), f['d']['seq'] == 1, f['level']))
    return R
def show(lab, V):
    print(lab)
    for first in (True, False):
        for c in ('1-8', '9-12', '13+', 'all'):
            row = []
            for R in V:
                g = [x for x in R if x[3] == first and (c == 'all' or x[2] == c)]
                if g: d = sum(x[1] for x in g); e = sum(x[0] for x in g); row.append(f"n {len(g):3} deaths {d:3} sum {e:5.1f} ratio {e / d if d else float('nan'):4.2f}")
            if row: print(f"  {'first' if first else 'later'} {c:5}", ' | '.join(row))
if __name__ == '__main__':
    old = NOW('old', ('-DAT_FIRST',)); base = NOW('base', ('-DAT_FIRST',), (('OTHER_DEATHS = 0.05', 'OTHER_DEATHS = 0.24'), ('TANK_DEATHS = 0.41', 'TANK_DEATHS = 0.096'), ('MAJOR_SAVES = 1.14', 'MAJOR_SAVES = 0.0'), ('GROUP_SAVES = 0.80', 'GROUP_SAVES = 0.0')))
    print('columns: the build before | with the enrage and what is ready')
    held = NOW('now')
    for sets in (('r6',), ('w1',), ('w2',), ('r5',), ('ib',), ('hx',), ('ie', 'ii', 'im', 'hu'), ('r5', 'ib', 'ie', 'ii', 'im', 'hx', 'hu')):
        ENRAGE['on'] = False; a = table(lambda f: chance(base, f), sets); ENRAGE['on'] = True; b = table(lambda f: chance(held if f['set'][0] == 'w' else old, f), sets); show(' '.join(sets), (a, b))
