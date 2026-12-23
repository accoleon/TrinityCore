"""One table per trash creature: the range of the stored runs of +18 and more (lowest to highest run, median in front), ours before, ours after.
Usage: creature_tables.py RETAIL.json OURS.json MORE.json
A run's value counts with 5 or more samples (casts a minute: 60 s alive). Health and hit sizes are at +24: retail unmitigated hits on others than the tank over the party's own 0.952 debuff
(on the tank, median of the runs without a tank debuff), ours from the effect's base points or DamageModifier; the size after armor and reductions agrees on both sides (hit-sizes.txt)."""
import collections as C, json, math, statistics as st, sys
from pathlib import Path
sys.argv, A = sys.argv[:1], sys.argv[1:]
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'i1903ja/readers')); import casts_lib as L
R, O, M = (json.load(open(f)) for f in A)
MODS = 1.9392999410629272 * 1.621000051498413; UNIT = 308506.65625 * MODS / 100; DPS = 6855.703125 * MODS
lvl = lambda k: 1 + round((1.07 ** (min(k, 10) - 1) * 1.1 ** max(k - 10, 0) - 1) * 100) / 100
q = lambda v, p: sorted(v)[int(round(p * (len(v) - 1)))]
MOD = {241808: 5, 241809: 1.5, 241813: 3, 241814: 3, 241816: 3, 241869: 7, 241872: 4, 241874: 2, 241876: 3, 241911: 3, 245139: 2.5, 245143: 3, 245146: 3.5, 245190: 3, 245855: 5, 245148: 2.5}
HP = {241808: 5.75, 241809: 1.2, 241813: 5, 241814: 4.5, 241816: 4.5, 245752: 4.5, 241869: 10, 241872: 5.5, 241874: 4.3, 241876: 4.75, 241911: 4.5, 245139: 4.5, 245143: 5, 245145: 4.75, 245146: 8.5, 245190: 4, 245567: .65, 245855: 7.5, 248666: .01}
HIT = {241814: [(1241214, 12)], 241816: [(1238439, 3.5)], 241869: [(1240280, 40), (1241464, 4)], 241874: [(1265400, 7)], 241876: [(1239871, 5)], 241911: [(1296519, 2.5)], 241813: [(1297699, 4), (1297701, 8)], 245139: [(1246687, 12), (1297778, 20)], 245145: [(1246847, 20)], 245146: [(1246957, 3)], 245148: [(1247030, 35)], 245855: [(1238725, 4)], 248666: [(1246825, 3.75)]}
CASTS = {241809: [1238053], 241813: [1297699], 241814: [1241214, 1297696], 241816: [1238440], 245752: [1239394, 1238440], 241869: [1240280, 1241463], 241872: [1309919], 241874: [1241226], 241876: [1239860], 241911: [1296518], 245139: [1246687, 1297778], 245143: [1246820], 245145: [1246847, 1246860, 1266207], 245146: [1246957, 1246986], 245567: [1238801], 245855: [1238687, 1238760]}
HITOF = {1241214: 1241214, 1238440: 1238439, 1239860: 1239871, 1246687: 1246687, 1297778: 1297778, 1246847: 1246847, 1240280: 1240280, 1241463: 1241464, 1297699: 1297699}
UNSEEN = {1238053, 1241226, 1246820, 1246860, 1266207}     # instant casts our events have no row for
MARK = {(245146, 1246957, 'first, s after the engage'): '3.6-5.3; the pair before Nanea 3.6-5.3 and 9.7-11.3', (245146, 1246986, 'first, s after the engage'): '9.7-12.0; the pair 9.7-12.0 and 15.7-17.3',
        (245855, 1238687, 'repeat, s'): '26.7 (25.5-27.9 set)', (241869, 1241463, 'repeat, s'): '20 (17-21 set, a Pulverize delays it)',
        (241814, 1241214, 'share at the tank'): '0.2 set', (245139, 1246687, 'share at the tank'): '0 with another on the list, 1 alone', (245139, 1297778, 'share at the tank'): '0 with another on the list, 1 alone'}
def starts(x, s, ours):
    """[start, how, end]: how = done, cut (an interrupt) or stop."""
    h = {v[0]: (k, v[1]) for k, v in L.INST.items()}.get(s)
    if h:                                                   # an instant cast our events have no row for: both sides from its hits
        out = []; last = -1e9
        for t in sorted(k[0] for k in x['hits'] if k[1] == h[0]):
            if t - last > h[1]: out.append((t, 'done', None))
            last = t
        return out
    b = sorted(c[0] for c in x['casts'] if c[1] == s and c[2] == 'begin'); f = sorted(c[0] for c in x['casts'] if c[1] == s and c[2] == 'cast'); i = sorted(k[0] for k in x['ints'] if k[2] == s)
    if b:
        out = []
        for n, t in enumerate(b):
            e = b[n + 1] if n + 1 < len(b) else 1e9
            d = next((a for a in f if t <= a <= min(e, t + 12)), None); c = next((a for a in i if t <= a <= min(e, t + 8)), None)
            out.append((t, 'cut' if c is not None and (d is None or c < d) else 'done' if d is not None else 'stop', d))
        return out
    return [(a, 'done', None) for a in f]
def run_values(D, r, e, ours):
    T = D['runs'][r]['tank']; U = [x for x in D['units'] if x['run'] == r and x['entry'] == e]; v = {}
    span = [s for x in U for s in L.life(x)]; alive = sum(b - a for a, b in span)
    v['units'] = [len(U)]; v['seconds alive each'] = [alive / len(U)] if U else []
    sw = sum(k[1] in (1, 1311572) for x in U for k in x['hits']); 
    if e in MOD and alive > 60: v['swings a second'] = [sw / alive]
    for s in CASTS.get(e, ()):
        if ours and s in UNSEEN: continue
        first, gap, dur, how = [], [], [], C.Counter()
        for x in U:
            S = starts(x, s, ours)
            for a, b in L.life(x):
                q_ = [c for c in S if a <= c[0] <= b]
                if q_: first.append(q_[0][0] - a)
                gap += [n[0] - p[0] for p, n in zip(q_, q_[1:])]
            for c in S:
                how[c[1]] += 1
                if c[2]: dur.append(c[2] - c[0])
        n = sum(how.values())
        if alive > 60: v[s, 'casts a minute alive'] = [60 * n / alive]
        if len(first) >= 3: v[s, 'first, s after the engage'] = [st.median(first)]
        if len(gap) >= 3: v[s, 'repeat, s'] = [st.median(gap)]
        if dur: v[s, 'cast time, s'] = [st.median(dur)]
        if dur and n >= 5: v[s, 'share interrupted'] = [how['cut'] / n]
        h = [k for x in U for k in x['hits'] if k[1] == HITOF.get(s)]
        c = C.defaultdict(set)
        for k in h: c[round(k[0] * 2)].add(k[3])
        if len(h) >= 5: v[s, 'share at the tank'] = [sum(k[3] == T for k in h) / len(h)]; v[s, 'players struck together'] = [st.mean(map(len, c.values()))]
    return v
def rng(D, runs, e, ours):
    out = C.defaultdict(list)
    for r in runs:
        for k, a in run_values(D, r, e, ours).items(): out[k] += a
    return out
RR = [i for i, r in enumerate(R['runs']) if r['level'] >= 18]; OO = range(len(O['runs']))
nodeb = {i for i, r in enumerate(R['runs']) if r['level'] == 24 and M[r['code']]['players'].get(str(r['tank']), ['', ''])[1] in ('DeathKnight', 'Monk')}
F = lambda v: f'{st.median(v):.2f} ({min(v):.2f}-{max(v):.2f}) n{len(v)}' if v else '-'
print(f'{len(RR)} stored runs of +18 and more, {len(O["runs"])} keys of ours (four +20, four +24). Median (lowest-highest run) and the number of runs.')
for e in MOD | {k: 0 for k in CASTS} | {248666: 0}:
    a, b = rng(R, RR, e, 0), rng(O, OO, e, 1)
    print(f'\n## {L.NAME[e]} {e}\n\n| value | logs | ours before | ours after | verdict |\n|---|---|---|---|---|')
    if e in HP:
        h = [x['maxhp'] for x in R['units'] if x['entry'] == e and x['level'] == 24 and x['maxhp']]
        base = 3.73e6 / 5.75 * HP[e] * lvl(24) * (1 if e == 248666 else 1.2)
        if h: print(f'| health at +24, M | {st.median(h)/1e6:.2f} (n {len(h)}) | {base/1e6:.2f} | = | {"equal" if .97 < base/st.median(h) < 1.03 else "DIFFERS"} |')
    sizes = ([(1311572 if e == 245148 else 1, None)] if e in MOD else []) + HIT.get(e, [])
    for s, bp in sizes:
        f = lvl(24) * (1 if e == 248666 else 1.2); own = (MOD[e] * 2 * DPS if bp is None else bp * UNIT) * f; v = []
        for x in R['units']:
            if x['entry'] != e or x['level'] != 24 or x['run'] not in nodeb: continue
            for k in x['hits']:
                if k[1] == s and k[4] and (k[7] or 0) == 1 and (bp is None or s not in (1238439, 1246957) or k[2]): v.append(k[4] / (1 if e in (245148, 248666) else .952))
        if e == 245143: v = [k for k in v if k > .75 * own]
        if len(v) > 4: print(f'| {"swing" if bp is None else L.SP.get(s, s)} {"" if bp is None else s} unmitigated at +24, k | {q(v,.5)/1e3:.0f} ({q(v,.1)/1e3:.0f}-{q(v,.9)/1e3:.0f}) n{len(v)} | {own/1e3:.0f} | = | {"equal" if .93 < own/q(v,.5) < 1.07 else "see note"} |')
    for k in sorted(set(a) | set(b), key=lambda k: (isinstance(k, tuple), str(k))):
        x, y = a.get(k), b.get(k); s, w = (k if isinstance(k, tuple) else (None, k))
        after = MARK.get((e, s, w), '=')
        m = st.median(y) if y else None
        ver = 'corrected' if after != '=' else 'no row in our events' if not y else '-' if not x else 'in the range' if min(x) <= m <= max(x) else 'outside'
        print(f'| {(L.SP.get(s, s) + " " + str(s) + ": ") if s else ""}{w} | {F(x)} | {F(y)} | {after} | {ver} |')
