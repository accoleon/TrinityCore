"""lastsec.py SETS SECONDS: before each gather's first death, per second: health of all, damage on the victim and on the others by creature and spell, heals on the victim; the members' distance from the tank."""
import sys, math
from lib import *
if __name__ == '__main__':
    A = G(*sys.argv[1].split(',')); n = int(sys.argv[2])
    for g in A:
        if not g['deaths'] or g['boss']: continue
        f = g['f']; t, v, k = g['deaths'][0]; M = ('Brew','Resto','Feral','Arms','Outlaw')
        print(f"== {g['set']} {g['s']} +{g['lv']} pulls {g['pulls']} n {g['n']} met {len(g['met'])}: {v} dead {t:.0f}, stand+{t-g['stand']:.0f}, first contact+{t-g['t0']:.0f}; all {[(round(a-t,1), m) for a, m, _ in g['deaths']]}")
        P = {m: f['POS'][m].at(t - 1) for m in M}; b = P['Brew']; print('   yd from tank:', {m: round(math.dist(P[m][2:], b[2:])) for m in M if m != 'Brew' and P[m] and b})
        for s in range(n, 0, -1):
            a, z = t - s, t - s + 1 + (.05 if s == 1 else 0); c = collections.Counter(); o = collections.Counter()
            for r in f['T'].span(a, z): (c if r[1] == v else o)[NAME.get(r[3], r[3]), r[4]] += r[5] / r[8] * 100
            h = collections.Counter()
            for r in f['H'].span(a, z):
                if r[2] == v: h[r[1]] += r[3] / (f['HP'][v].at(z) or [0,0,0,1])[3] * 100
            sg = [r[2] for r in f['stagger'] if r[0] <= z]
            print(f"   -{s}: " + ' '.join(f"{m[0]}{hp(f, m, z-.06):.0f}" for m in M) + f" | on {v} " + ', '.join(f'{x[0]}:{x[1]} {y:.0f}' for x, y in c.most_common(5)) + ' | others ' + ', '.join(f'{x[0]}:{x[1]} {y:.0f}' for x, y in o.most_common(4)) + f" | healed {' '.join(f'{m[0]}{y:.0f}' for m, y in h.items())}")
