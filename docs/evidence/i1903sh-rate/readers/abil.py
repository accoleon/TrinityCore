"""Per specialization and ability, seconds of the same number of creatures struck, nobody dead: casts a minute, damage a second, damage a hit and hits a cast; the lost damage of each ability.
`abil.py DB ROUTE SPEC LOBIN HIBIN`"""
from sh import *
def grp(name): return name
def run(db, route, spec, lo, hi, top=22, keys=None):
    L = load_ref(route); O = [s for s in load_ours(db, route) if not keys or s.name in keys]
    nm = lambda i: SPELLS.names.get(i) or L.names.get(i) or SPELLS.name(i)
    def side(S):
        sec = 0; D = C.Counter(); H = C.Counter(); K = C.Counter(); CR = C.Counter()
        for s in S:
            N = {x for x, k in struck(s).items() if k is not None and lo <= k <= hi}; sec += len(N)
            for d in s.dmg:
                if d[1] == spec and d[0] >= 0 and int(d[0]) in N:
                    n = nm(d[2]) if d[2] else 'Melee'
                    n += f' [{d[5]}]' if d[5] else ''
                    D[n] += d[3]; H[n] += 1; CR[n] += d[6]
            for c in s.casts:
                if c[1] == spec and c[0] >= 0 and int(c[0]) in N: K[nm(c[2])] += 1
        return sec, D, H, K, CR
    a, b_ = side([L]), side(O)
    print(f'\n## {route} {spec} at {BINS[lo][0]}-{BINS[hi][1]} creatures: log {a[0]} s, ours {b_[0]} s; damage a second {sum(a[1].values())/a[0]/1e3:.0f}k / {sum(b_[1].values())/b_[0]/1e3:.0f}k')
    print(f'{"ability":38} {"k/s log":>8} {"ours":>7} {"lost":>6} | {"casts/min":>12} | {"hits/s":>13} | {"k a hit":>13} | crit')
    ks = sorted(set(a[1]) | set(b_[1]), key=lambda n: -abs(a[1][n] / a[0] - b_[1][n] / b_[0]))[:top]
    for n in ks:
        x, y = a[1][n] / a[0] / 1e3, b_[1][n] / b_[0] / 1e3; f = lambda p, q: p / q if q else 0
        print(f'{n[:38]:38} {x:8.1f} {y:7.1f} {x-y:6.1f} | {a[3][n]/a[0]*60:5.1f} {b_[3][n]/b_[0]*60:5.1f} | {a[2][n]/a[0]:6.2f} {b_[2][n]/b_[0]:6.2f} | {f(a[1][n],a[2][n])/1e3:6.1f} {f(b_[1][n],b_[2][n])/1e3:6.1f} | {f(a[4][n],a[2][n]):.2f} {f(b_[4][n],b_[2][n]):.2f}')
    print('casts only:', ', '.join(f'{n} {a[3][n]/a[0]*60:.1f}/{b_[3][n]/b_[0]*60:.1f}' for n in sorted(set(a[3]) | set(b_[3]), key=lambda n: -a[3][n] / a[0] - b_[3][n] / b_[0]) if n not in ks and max(a[3][n] / a[0], b_[3][n] / b_[0]) * 60 > .3))
if __name__ == '__main__': run(sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4]), int(sys.argv[5]))
