"""begin.py SETS: what gathers with a death began with against those without, by route pulls; the first gathers beside them. Medians; for the readiness the share ready at the stand."""
import sys, math
from lib import *
from causes import cause, dist, BASE
GROUPS = (('first gather', lambda g: g['i'] == 0), ('4 to 8', lambda g: g['i'] > 0 and max(g['pulls']) <= 9), ('10 to 12', lambda g: g['i'] > 0 and min(g['pulls']) >= 10 and max(g['pulls']) <= 12), ('13 to 18', lambda g: g['i'] > 0 and min(g['pulls']) >= 13 and max(g['pulls']) <= 18), ('20 to 21', lambda g: min(g['pulls']) in (20, 21)))
def row(g):
    f = g['f']; t = g['stand']; M = list(f['N'].values()); x = {}
    for s in CD:
        if s != 114052 and s != 322109 and s != 2094: x['ready ' + CD[s][1]] = float(left(f, s, t) <= 1)
    x['health lowest'] = min(hp(f, m, g['t0']) for m in M); m = Series(f['mana']).at(g['t0']); x['healer mana'] = m and g['t0'] - m[0] < 40 and m[1] or None; x['members alive'] = sum(alive(f, m, g['t0']) for m in M)
    prev = f['T'].at(g['t0'] - 1); x['s since the last hit taken'] = g['t0'] - prev[0] if prev else None; x['fights still running'] = len(g['old']); x['met'] = len(g['met']); x['draw s'] = t - g['t0']
    x['farthest member yd, stand+3'] = max([dist(f, m, t + 3) for m in M if m != 'Brew'] or [0]); x['Spirits'] = sum(v[2] == 245855 for v in g['met'].values()); x['Matriarchs'] = sum(v[2] == 241808 for v in g['met'].values()); x['Yearlings'] = sum(v[2] == 241809 for v in g['met'].values())
    e = min(t + 20, g['deaths'][0][0] if g['deaths'] else 1e9); d = max(3, e - t); x['party M/s 20 s'] = sum(r[4] for r in f['D'].span(t, t + d)) / d / 1e6
    for n, r in (('tank', lambda m: m == 'Brew'), ('others', lambda m: m != 'Brew')): x[f'{n} lost %/s 20 s'] = sum(r_[5] / r_[8] * 100 for r_ in f['T'].span(t, t + d) if r(r_[1])) / d
    x['group cooldowns in 20 s'] = sum(t <= c < t + d for s in (108280, 98008, 97462) for c in f['C'].get(s, [])); x['Feast %/s 40 s'] = sum(r[5] / r[8] * 100 for r in f['T'].span(t, t + 40) if r[4] == 1238725) / 40
    x['chance'] = g['chance']; return x
if __name__ == '__main__':
    A = [g for g in G(*sys.argv[1].split(',')) if not g['boss'] and g['met']]; X = {id(g): row(g) for g in A}
    for lv in (20, 24):
        print(f'\n## +{lv}: '); cols = [(n, w, [g for g in A if g['lv'] == lv and fn(g) and bool(g['deaths']) == w]) for n, fn in GROUPS for w in (False, True)]; cols = [c for c in cols if c[2]]
        print(f"{'':32}" + ''.join(f"{n+(' DEATH' if w else ' ok'):>18}" for n, w, v in cols)); print(f"{'n':32}" + ''.join(f'{len(v):>18}' for n, w, v in cols))
        for k in X[id(A[0])]:
            out = []
            for n, w, v in cols:
                z = [X[id(g)][k] for g in v if X[id(g)][k] is not None]; out.append(f'{sum(z)/len(z):>18.0%}' if k.startswith('ready') and z else f'{med(z):>18.2f}' if z else f"{'-':>18}")
            print(f'{k:32}' + ''.join(out))
