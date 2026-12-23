#!/usr/bin/env python3
"""goremaw_echo.py PICKLE: per Goremaw's Bite 426591 the finisher damage in its 14 s, the echo 1309309 and their quotient; creatures struck; finisher casts."""
import sys, pickle, collections as C, statistics as S, bisect
D = pickle.load(open(sys.argv[1], 'rb')); F = {196819,328082,1269205,319175,319190,1269565,280720,282449,1269560,462241,462242,462243,462244,462247,462248}
FC = {196819,319175,280719,441776}
def go(p):
    d = sorted(p['d']); ts = [x[0] for x in d]; out = []; seen = -99
    hits = [x for x in d if x[1] == 426592]
    st = []
    for x in hits:
        if x[0] - (st[-1] if st else -99) > 3: st.append(x[0])
    c = sorted(t for t, s in p['c'] if s in FC)
    c = [t for i, t in enumerate(c) if i == 0 or t - c[i-1] > .3]
    for t in st:
        v = d[bisect.bisect_left(ts, t):bisect.bisect_left(ts, t + 14)]
        fin = C.Counter(); 
        for x in v:
            if x[1] in F: fin[x[1]] += x[2]
        out.append((sum(fin.values()), sum(x[2] for x in v if x[1] == 1309309), len({x[4] for x in v}), sum(t <= y < t + 14 for y in c), any(x[5] in (241812,244100,246404) for x in v), sum(x[2] for x in v), {k: sum(v.values()) for k, v in {'eviscerate': {s: fin[s] for s in (196819,328082,1269205)}, 'powder': {s: fin[s] for s in (319175,319190,1269565)}, 'technique': {s: fin[s] for s in (280720,282449,1269560)}, 'coup': {s: fin[s] for s in fin if 462240 < s < 462249}}.items()}))
    return out
G = {'ref': go(D['ref']['26968381']['Rogue-Subtlety']), 'logs': [], 'ours': []}
for r, X in D['ref'].items():
    if r != '26968381' and 'Rogue-Subtlety' in X: G['logs'] += go(X['Rogue-Subtlety'])
for k, X in D['ours'].items():
    if k[0] == 3 and 'Rogue-Subtlety' in X: G['ours'] += go(X['Rogue-Subtlety'])
for lo, hi in ((1, 2), (3, 4), (5, 7), (8, 11), (12, 15), (16, 99)):
    for g, v in G.items():
        w = [x for x in v if lo <= x[2] <= hi]
        if w: print(f"{lo}-{hi} creatures {g:5s} uses {len(w):3d}: finishers {S.mean(x[0] for x in w)/1e3:7.0f}k echo {S.mean(x[1] for x in w)/1e3:6.0f}k quotient {sum(x[1] for x in w)/max(1,sum(x[0] for x in w)):.3f} finisher casts {S.mean(x[3] for x in w):.1f} all damage {S.mean(x[5] for x in w)/1e3:.0f}k " + ' '.join(f"{k} {S.mean(x[6][k] for x in w)/1e3:.0f}" for k in w[0][6]))
