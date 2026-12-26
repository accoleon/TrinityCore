"""Outside the bursts, by creatures struck: every ability's casts and hits a minute and damage a second, 22980036, all logs, ours. binab.py DB SPEC [N]"""
from out import *
def side(S, spec):
    n = C.Counter(); c = C.Counter(); h = C.Counter(); a = C.Counter()
    for s in S:
        o = seconds(s, spec); n.update(v[1] for v in o.values())
        for x in s.casts:
            if x[1] == spec and int(x[0]) in o: c[o[int(x[0])][1], SPELLS.name(x[2])] += 1
        for d in s.dmg:
            if d[1] == spec and int(d[0]) in o: k = (o[int(d[0])][1], SPELLS.name(d[2])); h[k] += 1; a[k] += d[3]
    return n, c, h, a
spec = sys.argv[2]; N = int(sys.argv[3]) if len(sys.argv) > 3 else 16; L = logs(spec); Q = [side([s for s in L if s.name == MAIN[0]], spec), side(L, spec), side(ours(sys.argv[1]), spec)]
for b_ in range(4):
    print(f'\n{spec} {BINS[b_]} creatures: seconds {[q[0][b_] for q in Q]}   ability: casts/min | hits/min | k a hit | k/s  (22980036, all logs, ours)')
    for ab in sorted({k[1] for q in Q for k in q[3] if k[0] == b_}, key=lambda x: -max(q[3][b_, x] / max(q[0][b_], 1) for q in Q))[:N]:
        k = (b_, ab); f = lambda i, m: ' '.join(f'{q[i][k] * m / max(q[0][b_], 1):6.1f}' for q in Q)
        print(f'  {ab[:28]:28} {f(1, 60)} | {f(2, 60)} |', ' '.join(f'{q[3][k] / max(q[2][k], 1) / 1e3:6.1f}' for q in Q), '|', f(3, 1e-3))
