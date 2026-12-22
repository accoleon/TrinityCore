"""redirect.py PKL.. - the rogue's threat over its own damage on creatures it struck, at its threat_hold rows, by seconds since its last Tricks of the Trade"""
import collections as C, pickle, sys, statistics as st
from first import *
B = C.defaultdict(list)
for f in sys.argv[1:]:
    for tag, R in waves(f):
        for r in R:
            ev = r['ev']; tr = [(x[0], x[1]) for x in ev['cast'] if x[2] in (57934, 1224098)]
            for s, n, d in ev.get('hold', []):
                if r['cls'].get(n) != 4 or 'mine' not in d: continue
                g = {x[2] for x in ev['done'] if x[3] == d['entry'] and s - 20 < x[0] < s + 2}
                if len(g) != 1: continue
                G = next(iter(g)); own = [x for x in ev['done'] if x[2] == G and x[1] == n and x[0] <= s]
                if sum(x[5] for x in own) < 5e4: continue
                q = [s - a for a, m in tr if m == n and a <= s]; first = min((x[0] for x in own)); before = any(a <= first for a, m in tr if m == n)
                B['Tricks before the first strike' if before else 'struck before any Tricks', '0-6 s' if q and min(q) < 6 else '6-30 s' if q and min(q) < 30 else 'over 30 s' if q else 'none'].append(d['mine'] / sum(x[5] for x in own))
for k, v in sorted(B.items()): print(*k, len(v), 'threat per damage: median', round(st.median(v), 3), 'max', round(max(v), 2))
