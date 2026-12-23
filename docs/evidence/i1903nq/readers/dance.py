#!/usr/bin/env python3
"""dance.py PICKLE: Subtlety: uses a combat minute of its cooldowns; what stands round each Secret Technique, each Goremaw's Bite and each Shadow Blades."""
import sys, pickle, collections as C, statistics as S, bisect
D = pickle.load(open(sys.argv[1], 'rb')); spec = 'Rogue-Subtlety'; BOSS = {241812, 244100, 246404}
SD, SB, ST, GB, V = 185313, 121471, 280719, 426591, 1856
def dd(ts, g=.4):
    o = []
    for t in sorted(ts):
        if not o or t - o[-1] > g: o.append(t)
    return o
def combat(d):
    ts = sorted({int(x[0]) for x in d}); s = 0
    for a, b in zip(ts, ts[1:]): s += b - a if b - a <= 5 else 1
    return s
def go(p):
    c = C.defaultdict(list)
    for t, s in p['c']: c[s].append(t)
    c = {k: dd(v) for k, v in c.items()}; d = sorted(p['d']); ts = [x[0] for x in d]; m = combat(d) / 60
    g = dd([x[0] for x in d if x[1] == 426592], 3); r = {'min': m, 'uses': {}, 'st': [], 'gb': [], 'sb': []}
    last = lambda v, t: next((t - x for x in reversed(v) if x <= t + .05), 999)
    nxt = lambda v, t: next((x - t for x in v if x >= t - .05), 999)
    for n, s in (('dance', SD), ('blades', SB), ('technique', ST), ('vanish', V)): r['uses'][n] = len(c.get(s, []))
    r['uses']['goremaw'] = len(g)
    anc = dd([x[0] for x in d if x[1] == 1269560], .5)
    def near(t, a=0, b=2): 
        v = d[bisect.bisect_left(ts, t + a):bisect.bisect_left(ts, t + b)]; return len({x[4] for x in v}), any(x[5] in BOSS for x in v)
    for t in c.get(ST, []):
        n, b = near(t)
        dm = sum(x[2] for x in d[bisect.bisect_left(ts, t):bisect.bisect_left(ts, t + 2.5)] if x[1] in (280720, 282449, 1269560))
        r['st'].append(dict(n=n, boss=b, dance=last(c.get(SD, []), t) < 8, blades=last(c.get(SB, []), t) < 16, bite=last(g, t) < 14, clone=0 <= nxt(anc, t) < 2.5, dmg=dm))
    for t in g: r['gb'].append(dict(n=near(t)[0], dance=nxt(c.get(SD, []), t), indance=last(c.get(SD, []), t), st=nxt(c.get(ST, []), t), lastst=last(c.get(ST, []), t), blades=min(last(c.get(SB, []), t) < 16, 1) or nxt(c.get(SB, []), t) < 4, nst=sum(t <= x < t + 14 for x in c.get(ST, []))))
    for t in c.get(SB, []): r['sb'].append(dict(st=nxt(c.get(ST, []), t), nst=sum(t <= x < t + 16 for x in c.get(ST, [])), nsd=sum(t - 1 <= x < t + 16 for x in c.get(SD, [])), bite=last(g, t) < 14 or nxt(g, t) < 5, n=near(t)[0]))
    return r
G = {'ref': [go(D['ref']['26968381'][spec])], 'logs': [go(X[spec]) for r, X in D['ref'].items() if r != '26968381' and spec in X], 'ours': [go(X[spec]) for k, X in D['ours'].items() if k[0] == 3 and spec in X]}
sh = lambda v, f: f"{sum(bool(f(x)) for x in v)/max(1,len(v))*100:3.0f}%"
for g, R in G.items():
    m = sum(r['min'] for r in R); print(g, f"{m:.0f} combat min;", ' '.join(f"{k} {sum(r['uses'][k] for r in R)/m:.2f}/min" for k in R[0]['uses']))
    for b in (False, True):
        v = [x for r in R for x in r['st'] if x['boss'] == b]
        if v: print('   Secret Technique', 'boss' if b else 'trash', len(v), *(f"{k} {sh(v, lambda x: x[k])}" for k in ('dance', 'blades', 'bite', 'clone')), f"all four {sh(v, lambda x: x['dance'] and x['blades'] and x['bite'])} median damage {S.median(x['dmg'] for x in v)/1e3:.0f}k")
    v = [x for r in R for x in r['gb']]; print("   Goremaw's Bite", len(v), 'in dance', sh(v, lambda x: x['indance'] < 8), 'dance within 3 s', sh(v, lambda x: x['dance'] < 3), 'blades', sh(v, lambda x: x['blades']), 'techniques in 14 s: ' + ' '.join(f"{k}: {n/len(v)*100:.0f}%" for k, n in sorted(C.Counter(x['nst'] for x in v).items())), f"median next technique {S.median(x['st'] for x in v):.1f}, technique just before (<3 s) {sh(v, lambda x: x['lastst'] < 3)}")
    v = [x for r in R for x in r['sb']]; print("   Shadow Blades", len(v), 'with bite', sh(v, lambda x: x['bite']), 'techniques in 16 s', S.mean(x['nst'] for x in v), 'dances', S.mean(x['nsd'] for x in v), 'creatures', S.mean(x['n'] for x in v), f"first technique after {S.median(x['st'] for x in v):.1f}")
