#!/usr/bin/env python3
"""buffs.py RUNID SPEC [MINPCT]: every buff the logged player carried on its hits: share of the hits (trash, bosses), and its points of critical share
from a least-squares fit over all buffs at once with a constant per ability."""
import sys, collections as C
sys.path.insert(0, __file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import numpy as np, abil
mpc = abil.mpc; rid, spec = sys.argv[1], sys.argv[2]; mn = float(sys.argv[3]) if len(sys.argv) > 3 else 3
runs = abil.RUNS if rid == 'all' else rid.split(','); sp = mpc.Spells(); rows = []
for r_, r, end in abil.refs(runs):
    pl, own = r.players(), r.owner(); act, ab = r.master(); fr = set(pl) | set(own); sp.names.update({k: n for k, n in ab.items() if n})
    for e in mpc.ref_damage_events(r, 0, end):
        s = e.get('sourceID')
        if e['type'] != 'damage' or s not in pl or pl[s]['spec'] != spec or e.get('targetID') in fr or not e.get('amount'): continue
        rows.append((r_, e['abilityGameID'], e.get('hitType') == 2, act.get(e['targetID'], {}).get('subType') == 'Boss', frozenset(int(x) for x in (e.get('buffs') or '').split('.') if x)))
ab = C.defaultdict(lambda: [0, 0])
for r_, a, c, b, bf in rows: ab[a][0] += 1; ab[a][1] += c
rows = [x for x in rows if ab[x[1]][0] >= 60 and 0.05 < ab[x[1]][1] / ab[x[1]][0] < 0.95]
n = len(rows); cnt = C.Counter(b for x in rows for b in x[4]); use = [b for b, k in cnt.items() if mn / 100 * n < k < (1 - mn / 100) * n]
al = sorted({(x[0], x[1]) for x in rows}); ai = {a: i for i, a in enumerate(al)}; bi = {b: len(al) + i for i, b in enumerate(use)}
X = np.zeros((n, len(al) + len(use)), np.float32); y = np.array([x[2] for x in rows], float)
for i, x in enumerate(rows):
    X[i, ai[(x[0], x[1])]] = 1
    for b in x[4]:
        if b in bi: X[i, bi[b]] = 1
X = X.astype(float); G = X.T @ X + np.eye(X.shape[1]) * 1.0; co = np.linalg.solve(G, X.T @ y); se = np.sqrt(np.diag(np.linalg.inv(G)) * 0.24)
nb = max(1, sum(x[3] for x in rows)); nt = max(1, n - nb)
print(f'{rid} {spec}: {n} hits that can crit, share {y.mean() * 100:.1f}')
for b, k in sorted(cnt.items(), key=lambda kv: -kv[1]):
    if k < mn / 100 * n: continue
    t = sum(b in x[4] for x in rows if not x[3]) / nt * 100; o = sum(b in x[4] for x in rows if x[3]) / nb * 100
    print(f"{b:8d} {sp.name(b)[:34]:34s} trash {t:5.1f}% bosses {o:5.1f}% | " + (f'{co[bi[b]] * 100:+5.1f} +- {se[bi[b]] * 100:.1f}' if b in bi else ''))
