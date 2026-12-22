"""mult.py PKL.. - the tank's threat over its damage on the same creature, at the threat_hold rows of members against an entry that stood alone"""
import collections as C, pickle, sys, statistics as st
from first import *
for f in sys.argv[1:]:
    for tag, R in waves(f):
        q = []
        for r in R:
            ev = r['ev']; tank = next((n for n, k in r['cls'].items() if k in TANKS), '')
            for s, n, d in ev.get('hold', []):
                if d.get('against') != tank or not d.get('hers'): continue
                g = {x[2] for x in ev['done'] if x[3] == d['entry'] and s - 20 < x[0] < s + 2}
                if len(g) != 1: continue
                G = next(iter(g)); dm = sum(x[5] for x in ev['done'] if x[2] == G and x[1] == tank and x[0] <= s and not x[10])
                mine = sum(x[5] for x in ev['done'] if x[2] == G and x[1] == n and x[0] <= s)
                if dm > 2e4: q.append((d['hers'] / dm, d['mine'] / mine if mine else 0))
        if q: print(tag, len(q), 'tank threat per damage: median', round(st.median(x[0] for x in q), 2), 'quartiles', [round(x, 2) for x in st.quantiles([x[0] for x in q], n=4)] if len(q) > 3 else '', 'member', round(st.median(x[1] for x in q), 2))
