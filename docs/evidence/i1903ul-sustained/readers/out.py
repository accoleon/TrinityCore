"""Outside the bursts: the seconds of a place's fights from second 20 on, without the member's own major cooldown (20 s from its cast) and with
the member alive. out.py DB [SPEC]: damage a second per place and by creatures struck, log and ours, then casts a minute and hits a cast."""
from base import *
BINS = ((1, 1), (2, 3), (4, 6), (7, 99))
def bn(n): return next(i for i, (a, c) in enumerate(BINS) if a <= n <= c)
def seconds(s, spec):
    """second -> (place, bin) of the seconds outside bursts"""
    if not hasattr(s, '_tg'):
        s._tg = C.defaultdict(set)
        for d in s.dmg:
            if d[0] >= 0: s._tg[int(d[0])].add(d[4])
        s._pd = C.Counter()
        for d in s.dmg: s._pd[int(d[0])] += d[3]
        s._start = {}; last = -99; st = 0
        for x in sorted(s._tg):
            if x - last > 5: st = x
            s._start[x] = st; last = x
    big = [(c[0], c[0] + BIG[spec][c[2]]) for c in s.casts if c[1] == spec and c[2] in BIG[spec]]
    dead = [(a, z) for a, z, q in s.dead if q == spec]; out = {}
    for x, tg in s._tg.items():
        pl = next((p for p, (a, z) in s.places.items() if a <= x < z), None)
        if pl is None or x - s._start[x] < 20 or any(a - 1 <= x < z for a, z in big) or any(a <= x <= z for a, z in dead): continue
        first = s.places[pl][0]
        if x - first < 20 or sum(s._pd[y] for y in range(x - 1, x + 2)) < 6e5: continue   # the tank alone on its way with a pack
        out[x] = (pl, bn(len(tg | s._tg.get(x - 1, set()) | s._tg.get(x + 1, set()))))
    return out
def dps(s, spec, o):
    D = C.Counter(); N = C.Counter(o.values())
    for d in s.dmg:
        if d[1] == spec and int(d[0]) in o and d[0] >= 0: D[o[int(d[0])]] += d[3]
    return N, D
def grp(S, spec, key):
    N = C.Counter(); D = C.Counter()
    for s in S:
        n, d = dps(s, spec, seconds(s, spec))
        for k, v in n.items(): N[key(k)] += v
        for k, v in d.items(): D[key(k)] += v
    return N, D
def main(db, specs):
    O = ours(db); 
    for spec in specs:
        L = logs(spec); M = [s for s in L if s.name in MAIN]
        print(f'\n# {spec}: logs {[s.name for s in L]}')
        for title, key in (('place', lambda k: k[0]), ('creatures struck', lambda k: BINS[k[1]])):
            print(f'{title:22} | sec a key: 229 269 ours | k/s: 229 269 all-logs ours')
            sides = [grp([s for s in L if s.name == MAIN[0]], spec, key), grp([s for s in L if s.name == MAIN[1]], spec, key), grp(L, spec, key), grp(O, spec, key)]
            for k in dict.fromkeys(list(bp.places.Layout(LAY).data and [p['name'] for p in bp.places.Layout(LAY).places]) + sorted({k for x in sides for k in x[0]}, key=str)):
                if not any(x[0][k] for x in sides): continue
                r = lambda x: f'{x[1][k] / x[0][k] / 1e3:5.0f}' if x[0][k] else '    -'
                print(f'{str(k):22} | {sides[0][0][k]:4} {sides[1][0][k]:4} {sides[3][0][k] / len(O):4.0f} |', *(r(x) for x in sides))
        def rates(S):
            c = C.Counter(); h = C.Counter(); a = C.Counter(); n = 0
            for s in S:
                o = seconds(s, spec); n += len(o)
                for x in s.casts:
                    if x[1] == spec and int(x[0]) in o: c[SPELLS.name(x[2])] += 1
                for d in s.dmg:
                    if d[1] == spec and int(d[0]) in o: h[SPELLS.name(d[2])] += 1; a[SPELLS.name(d[2])] += d[3]
            n = max(n, 1); return {q: (c[q] * 60 / n, h[q] * 60 / n, a[q] / n / 1e3) for q in set(c) | set(h)}
        A, B, Z, Q = (rates(x) for x in ([s for s in L if s.name == MAIN[0]], [s for s in L if s.name == MAIN[1]], L, O)); z = (0, 0, 0)
        print('ability                          casts/min 229 269 all ours | hits/min 229 269 all ours | k/s 229 269 all ours')
        for q in sorted(set(Z) | set(Q), key=lambda q: -max(Z.get(q, z)[2], Q.get(q, z)[2], Z.get(q, z)[0] / 10))[:45]:
            v = [x.get(q, z) for x in (A, B, Z, Q)]
            print(f'{q[:30]:30}', *(f'{x[0]:5.1f}' for x in v), '|', *(f'{x[1]:6.1f}' for x in v), '|', *(f'{x[2]:5.1f}' for x in v))
if __name__ == '__main__': main(sys.argv[1], sys.argv[2:] or list(BIG))
