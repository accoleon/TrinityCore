#!/usr/bin/env python3
"""trigger.py SPEC CHILD PARENTS [DB]: groups of hits of CHILD (hits within 50 ms are one group), and which of PARENTS hit or was cast in the 150 ms around each; then the other way:
the share of each parent's groups with a CHILD group beside it, by whether another creature was struck within 3 s. The logs, then ours."""
import sys, bisect, collections as C
from abil import refs, mpc
spec, child, par = sys.argv[1], int(sys.argv[2]), list(map(int, sys.argv[3].split(',')))
def groups(ts, w=.05):
    out = []
    for t in sorted(ts):
        if not out or t - out[-1][1] > w: out.append([t, t])
        else: out[-1][1] = t
    return [a for a, _ in out]
def near(v, t, a, b): return bisect.bisect_right(v, t + b) > bisect.bisect_left(v, t - a)
def show(lbl, hits, casts, cnt):
    g = groups(hits[child]); pg = {p: groups(hits[p]) for p in par}
    w = C.Counter('+'.join(str(p) for p in par if near(pg[p], t, .15, .15)) or 'none' for t in g)
    line = f'{lbl}: {len(g)} groups of {child}; beside {dict(w.most_common(6))}'
    for p in par:
        two = [t for t in pg[p] if cnt(t) >= 2]; c = groups(casts[p])
        line += f' | {p}: {len(pg[p])} hit groups, {len(c)} casts, {len(two)} with 2+ creatures, child beside {sum(near(g, t, .15, .15) for t in two) / max(len(two), 1):.0%}'
    print(line)
for rid, r, end in refs():
    me = [a for a, p in r.players().items() if p['spec'] == spec]
    if not me: continue
    hits, casts = C.defaultdict(list), C.defaultdict(list); st = []
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] == 'damage' and e.get('sourceID') in me:
            t = r.fs(e['timestamp']); hits[e['abilityGameID']].append(t); st.append((t, (e.get('targetID'), e.get('targetInstance'))))
    for e in r.events('Casts', 'Friendlies', 0, end):
        if e['type'] == 'cast' and e.get('sourceID') in me: casts[e['abilityGameID']].append(r.fs(e['timestamp']))
    st.sort(key=lambda x: x[0]); tt = [x[0] for x in st]
    show(rid, hits, casts, lambda t: len({k for _, k in st[bisect.bisect_left(tt, t - 1.5):bisect.bisect_right(tt, t + 1.5)]}))
if len(sys.argv) > 4:
    o = mpc.Ours(sys.argv[4])
    for P in o.parties():
        for gd, m in P.members.items():
            if m['spec'] != spec: continue
            hits, casts = C.defaultdict(list), C.defaultdict(list); st = []
            for t, _, d in o.rows([gd], 'damage', 'done', P.start, P.last, P.run):
                hits[d['spell']].append(t / 1000); st.append((t / 1000, d.get('target_guid')))
            for t, s, _, _ in mpc.dedupe_casts(mpc.our_casts(P, gd, P.start, P.last, ('rotation', 'cooldown', 'item'))): casts[s].append(t / 1000)
            st.sort(key=lambda x: x[0]); tt = [x[0] for x in st]
            show('ours', hits, casts, lambda t: len({k for _, k in st[bisect.bisect_left(tt, t - 1.5):bisect.bisect_right(tt, t + 1.5)]}))
