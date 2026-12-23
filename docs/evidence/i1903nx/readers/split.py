#!/usr/bin/env python3
"""split.py PKL [trash|boss|all]: per number of creatures struck in a 5 s window (1-2, 3-5, 6-7, 8+): share of the windows, and per ability (and per summon) casts a minute, hits a minute,
mean hit, critical share, k/s; the log nMqTCFLx9XH31vG6#14, the other Blood logs pooled, our +24 and our +20 keys pooled. Ranked by the k/s missing against the first log."""
import sys, pickle, collections as C
D = pickle.load(open(sys.argv[1], 'rb')); what = sys.argv[2] if len(sys.argv) > 2 else 'all'; BOSS = {241812, 244100, 246404}
B = ['1-2', '3-5', '6-7', '8+']; bk = lambda n: B[0] if n < 3 else B[1] if n < 6 else B[2] if n < 8 else B[3]
PET = {27893: 'weapon', 217228: 'beast', 26125: 'ghoul'}; names = {k: n for v in D.values() for k, n in v.get('names', {}).items()}
def side(vs):
    n = C.Counter(); r = {b: C.defaultdict(lambda: [0, 0, 0, 0]) for b in B}
    for v in vs:
        W = C.defaultdict(set); bw = set()
        for d in v['dm']:
            W[int(d[0] // 5)].add(d[5])
            if d[7] in BOSS: bw.add(int(d[0] // 5))
        w = {k: bk(len(s)) for k, s in W.items() if what == 'all' or (k in bw) == (what == 'boss')}; n.update(w.values())
        for d in v['dm']:
            b = w.get(int(d[0] // 5))
            if b: x = r[b][(PET.get(d[3], 'pet') if d[3] else 'own', d[1])]; x[1] += 1; x[2] += d[2]; x[3] += d[4]
        for t, s in v['cs']:
            b = w.get(int(t // 5))
            if b: r[b][('own', s)][0] += 1
    return n, r
S = {'log14': side([v for k, v in D.items() if k == 'log 26968381']), 'logs': side([v for k, v in D.items() if k.startswith('log ') and k != 'log 26968381']),
     '+24': side([v for k, v in D.items() if k.startswith('+24')]), '+20': side([v for k, v in D.items() if k.startswith('+20')])}
for b in B:
    print(f"\n== {what}, {b} creatures: " + '; '.join(f"{k} {S[k][0][b] / max(1, sum(S[k][0].values())) * 100:.0f}% of {sum(S[k][0].values()) * 5} s, {sum(x[2] for x in S[k][1][b].values()) / max(1, S[k][0][b]) / 5000:.0f} k/s" for k in S))
    def c(k, q):
        n = S[k][0][b]; x = S[k][1][b].get(q)
        if not n or not x: return (0, 0, 0, 0, 0)
        return (x[0] * 12 / n, x[1] * 12 / n, x[2] / max(1, x[1]) / 1000, x[3] / max(1, x[1]) * 100, x[2] / n / 5000)
    ks = {q for k in S for q in S[k][1][b]}
    print(f"{'ability':34s}" + ''.join(f"| {k:^31s}" for k in S) + '  (casts/min hits/min mean hit k, crit %, k/s)')
    for q in sorted(ks, key=lambda q: c('+24', q)[4] - c('log14', q)[4]):
        v = [c(k, q) for k in S]
        if max(x[4] for x in v) > 2 or max(x[0] for x in v) > .8: print(f"{q[0]:6s} {q[1]:7d} {names.get(q[1], '')[:18]:18s} " + ''.join(f"| {x[0]:4.1f} {x[1]:6.1f} {x[2]:6.1f} {x[3]:3.0f} {x[4]:6.1f} " for x in v))
