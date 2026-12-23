#!/usr/bin/env python3
"""dense.py SPEC DB: while the party strikes 8 or more creatures: how many it strikes in 3 s, how many the dealer strikes, the hits of its area spells per
cast window (hits within 150 ms), casts a minute, idle share, per bucket of the number of creatures (8-9, 10-12, 13+)."""
import sys, collections as C, statistics as S
from abil import refs, ref_side, our_side, mpc
from bytargets_lib import party_ref, party_our, alive
B = ((5, 7), (8, 9), (10, 12), (13, 99))
def rows(sides):
    res = {b: C.Counter() for b in B}; hits = {b: C.defaultdict(list) for b in B}
    for n, (dm, cs), names in sides:
        own = C.defaultdict(set); amt = C.Counter(); cc = C.Counter(int(c[0]) for c in cs)
        for t, s, a, pet, cr, tg, k in dm: own[int(t)].add(tg); amt[int(t)] += a
        grp = {}
        for t, s, a, pet, cr, tg, k in sorted(dm):
            if pet or not s: continue
            key = names(s); g = grp.get(key)
            if g and t - g[0] < .15: g[1].add(tg)
            else:
                if g: fin(g, key, n, hits)
                grp[key] = [t, {tg}]
        for key, g in grp.items(): fin(g, key, n, hits)
        for t in list(n):
            k = alive(n, t); b = next((b for b in B if b[0] <= k <= b[1]), None)
            if not b: continue
            r = res[b]; r['s'] += 1; r['alive'] += k; r['own'] += len(set().union(*[own.get(x, set()) for x in (t - 1, t, t + 1)])); r['amt'] += amt[t]; r['cast'] += cc[t]
            r['quiet'] += not any(own.get(x) for x in (t - 1, t, t + 1)) and not any(cc[x] for x in (t - 1, t, t + 1))
    return res, hits
def fin(g, key, n, hits):
    k = alive(n, g[0]); b = next((b for b in B if b[0] <= k <= b[1]), None)
    if b: hits[b][key].append(len(g[1]))
spec, db = sys.argv[1:3]; sp = mpc.Spells(); R = [[], [], []]; first = True
for rid, r, end in refs():
    v = ref_side(r, end, spec)
    if not v: continue
    sp.names.update({k: n for k, n in r.master()[1].items() if n}); n = party_ref(r, end)
    for s in v: R[0 if first else 1].append((n, s, sp.name))
    first = False
o = mpc.Ours(db)
for P in o.parties():
    if spec not in {m['spec'] for m in P.members.values()}: continue
    n = party_our(P); o2 = type('o', (), {'parties': lambda self, l, P=P: [P], 'rows': o.rows})()
    for s in our_side(o2, spec): R[2].append((n, s, sp.name))
X = [rows(x) for x in R]; print(spec)
for b in B:
    print('creatures', b)
    for lab, (res, hits) in zip(('ref', 'others', 'ours'), X):
        r = res[b]; s = max(r['s'], 1)
        print(f"  {lab:7s} {r['s']:5d} s  alive {r['alive']/s:5.1f}  struck {r['own']/s:5.1f}  k/s {r['amt']/s/1000:6.0f}  casts/min {r['cast']/s*60:5.1f}  quiet {r['quiet']/s*100:4.1f}%  ",
              '  '.join(f"{k} {S.mean(v):.1f} x{len(v)/s*60:.0f}" for k, v in sorted(hits[b].items(), key=lambda kv: -sum(kv[1]))[:9]))
