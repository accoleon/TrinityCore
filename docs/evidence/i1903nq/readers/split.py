#!/usr/bin/env python3
"""split.py PICKLE DB: the gap at each boss by dealer against the reference log, k/s: carried creatures (damage on others than the boss), dead seconds, silence (seconds past
1.5 s after a cast above the reference's, Bladestorm's 4.2 s left out), Heroism (the damage above the rate outside it, ours alone have it), and the rest: damage a second while casting."""
import sys, sqlite3, json, collections as C, statistics as S, boss_lib as B
D = B.D; db = sqlite3.connect(f'file:{sys.argv[2]}?mode=ro', uri=True)
gu = {n: g for g, n in db.execute('select guid,name from bot')}
def deadspans(g, k):
    o = []; a = None
    for t, ty in db.execute("select t,type from event where run_id=3 and guid=? and feature='death' and type in ('died','revived') order by t", (g,)):
        if ty == 'died': a = t
        elif a: o.append((a, t)); a = None
    if a: o.append((a, a + 6e5))
    return o
def start(k, X):  # the epoch of the pickle's second 0: the first damage row of the first member
    s = next(s for s in X if X[s]['d']); x = min(X[s]['d']); g = X[s]['g']
    for t, p in db.execute("select t,payload from event where run_id=3 and guid=? and feature='damage' and type='done' order by t limit 4000", (g,)):
        d = json.loads(p)
        if d.get('target_guid') == x[4] and (d.get('spell') or 0) == x[1] and (d.get('amount') or 0) == x[2]: return t - x[0] * 1000
R = {}
def one(X, s, a, z, b, ds):
    p = X[s]; T = z - a; d = [x for x in p['d'] if a <= x[0] <= z]; c = [a] + sorted(t for t, i in p['c'] if a <= t <= z) + [z]; bs = sorted(t for t, i in p['c'] if i == 446035)
    dead = sum(max(0, min(z, v) - max(a, u)) for u, v in ds); idle = 0
    for x, y in zip(c, c[1:]):
        lim = 1.5 if not any(-.1 <= x - t < 4.2 for t in bs) else 4.5
        g = max(0, y - x - lim) - sum(max(0, min(y, v) - max(x, u)) for u, v in ds); idle += max(0, g)
    hs = B.spans(p, B.AURA['heroism'], 0, z); h = lambda t: any(u <= t < v for u, v in hs); on = [x for x in d if x[5] == b]
    ht = sum(h(a + i) for i in range(int(T))); hd = sum(x[2] for x in on if h(x[0])); od = sum(x[2] for x in on)
    base = (od - hd) / max(1, T - ht - dead); her = max(0, hd - base * ht)
    return dict(T=T, on=od / T / 1e3, off=(sum(x[2] for x in d) - od) / T / 1e3, dead=dead / T, idle=idle / T, her=her / T / 1e3, base=(od - her) / max(1, T - dead - idle) / 1e3)
G = C.defaultdict(list); ref = D['ref']['26968381']
for b in B.BOSS:
    for s in B.SP:
        for a, z in B.pulls(ref, b): G[(b, s, 'ref')].append(one(ref, s, a, z, b, []))
        for k, X in D['ours'].items():
            if k[0] != 3 or k[1] in ('ca', 'cb'): continue
            t0 = R.setdefault(k, start(k, X)); ds = [((u - t0) / 1000, (v - t0) / 1000) for u, v in deadspans(X[s]['g'], k)]
            for a, z in B.pulls(X, b): G[(b, s, '+20' if k[1][0] == 'a' else '+24')].append(one(X, s, a, z, b, ds))
m = lambda v, f: S.mean(e[f] for e in v)
tot = C.defaultdict(lambda: [0] * 8)
for (b, s, g), v in sorted(G.items(), key=str):
    if g == 'ref': continue
    r = G[(b, s, 'ref')]; A, O = m(r, 'on') + m(r, 'off'), m(v, 'on') + m(v, 'off'); rate = m(v, 'base')
    x = [A, O, m(r, 'off') - m(v, 'off'), m(v, 'dead') * rate, (m(v, 'idle') - m(r, 'idle')) * rate, -m(v, 'her')]
    x.append(A - O - sum(x[2:]))
    print(f"{g} {B.BOSS[b]:12s} {s:18s} n={len(v)} log {A:4.0f} ours {O:4.0f} gap {A-O:4.0f} = carried {x[2]:4.0f}, dead {x[3]:3.0f} ({m(v,'dead')*100:.0f}%), silent {x[4]:3.0f} ({m(v,'idle')*100:.0f}% / {m(r,'idle')*100:.0f}%), Heroism {x[5]:3.0f}, rate while casting {x[6]:4.0f} ({m(v,'base'):.0f} / {m(r,'base'):.0f})")
    for i, y in enumerate(x): tot[(g, B.BOSS[b])][i] += y
for k, x in tot.items(): print('party', *k, f"log {x[0]:.0f} ours {x[1]:.0f} = {x[1]/x[0]:.2f}; carried {x[2]:.0f} dead {x[3]:.0f} silent {x[4]:.0f} Heroism {x[5]:.0f} rate {x[6]:.0f}")
