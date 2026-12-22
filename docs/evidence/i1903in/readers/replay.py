"""replay.py: every recorded gather of party run 6 taken apart by the size choice again: the creatures met, in the order they came, the largest first part whose chance stays under the limit (the first pack of three is taken in any case), then the rest the same way. `before`: the chance and the removals of the recorded build. `now`: the tree's. The later parts of a gather begin with no major and no group cooldown. Kill seconds are the projection's; a further gather costs GAP seconds."""
from projlib import *
GAP = 15; LIMIT = .25
def secs(L, f, g): r = ask(L, f, targets=g); return r[0] if r and r[0] else 200.0
def part(L, f, g): t0 = min(x[2] for x in g); return [(h, e, max(0.0, a - t0)) for h, e, a in g]
def split(L, f):
    g = sorted(met(f), key=lambda x: x[2]); out = []; k = dict(f); first = True
    while g:
        n = len(g)
        while n > 3 and chance(L, k, targets=part(L, k, g[:n]), draw=max(4.0, min(40.0, part(L, k, g[:n])[-1][2] + 4))) > LIMIT: n -= 1
        p = part(L, k, g[:n]); d = max(4.0, min(40.0, p[-1][2] + 4)); out.append((n, chance(L, k, targets=p, draw=d), secs(L, k, p) if n else 0)); g = g[n:]
        k = dict(f, group_ready=0.0); k['d'] = dict(f['d'], burst_ready=0.0, lust=False)
    return out
if __name__ == '__main__':
    old = NOW('base', ('-DAT_FIRST',), (('OTHER_DEATHS = 0.05', 'OTHER_DEATHS = 0.24'), ('TANK_DEATHS = 0.41', 'TANK_DEATHS = 0.096'), ('MAJOR_SAVES = 1.14', 'MAJOR_SAVES = 0.0'), ('GROUP_SAVES = 0.80', 'GROUP_SAVES = 0.0'))); hist = NOW('old', ('-DAT_FIRST',)); now = NOW('now')
    for lv in (20, 24):
        for first in (True, False):
            R = [f for f in F if f['set'] == 'r6' and f['level'] == lv and met(f) and (f['d']['seq'] == 1) == first]; ENRAGE['on'] = False; a = [split(old, f) for f in R]; ENRAGE['on'] = True; b = [split(now, f) for f in R]
            whole = [chance(hist, f) for f in R]; held = [chance(now, f) for f in R]
            print(f"+{lv} {'first' if first else 'later'} gathers {len(R)} deaths {sum(died(f) is not None for f in R)}: met median {q([len(met(f)) for f in R], .5)[0]}, chance as fought {sum(whole):.1f}, the same with the removals held {sum(held):.1f} | before: first part median {q([x[0][0] for x in a], .5)[0]}, gathers {sum(map(len, a))}, their chance {sum(y[1] for x in a for y in x):.1f}, seconds {sum(y[2] for x in a for y in x) + GAP * sum(len(x) - 1 for x in a):.0f} | now: first part median {q([x[0][0] for x in b], .5)[0]}, gathers {sum(map(len, b))}, their chance {sum(y[1] for x in b for y in x):.1f}, seconds {sum(y[2] for x in b for y in x) + GAP * sum(len(x) - 1 for x in b):.0f}")
