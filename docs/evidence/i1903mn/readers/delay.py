#!/usr/bin/env python3
"""delay.py SPEC CHILD NOTBESIDE: the logged hit groups of CHILD with none of NOTBESIDE within 150 ms: for every spell hit or cast by the player, the 100 ms bin of the delay (0-3 s before the
group) that holds the most of them, against the mean bin: a fixed delay stands out."""
import sys, bisect, collections as C
from abil import refs, mpc
def groups(ts, w=.05):
    out = []
    for t in sorted(ts):
        if not out or t - out[-1][1] > w: out.append([t, t])
        else: out[-1][1] = t
    return [a for a, _ in out]
def near(v, t, a, b): return bisect.bisect_right(v, t + b) > bisect.bisect_left(v, t - a)
spec, child, no = sys.argv[1], int(sys.argv[2]), list(map(int, sys.argv[3].split(',')))
sp = mpc.Spells(); H = C.defaultdict(C.Counter); n = 0
for rid, r, end in refs():
    me = [a for a, p in r.players().items() if p['spec'] == spec]
    if not me: continue
    sp.names.update({k: x for k, x in r.master()[1].items() if x}); ev = C.defaultdict(list)
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] == 'damage' and e.get('sourceID') in me: ev[('hit', e['abilityGameID'])].append(r.fs(e['timestamp']))
    for e in r.events('Casts', 'Friendlies', 0, end):
        if e.get('sourceID') in me: ev[(e['type'], e['abilityGameID'])].append(r.fs(e['timestamp']))
    g = {k: groups(v) for k, v in ev.items()}
    for t in g[('hit', child)]:
        if any(near(g.get(('hit', p), []), t, .15, .15) for p in no): continue
        n += 1
        for k, v in g.items():
            for i in range(bisect.bisect_left(v, t - 3), bisect.bisect_left(v, t - .02)): H[k][int((t - v[i]) * 10)] += 1
print(n, 'groups')
out = []
for k, h in H.items():
    b, c = h.most_common(1)[0]; out.append((c, k, b, sum(h.values()) / 30))
for c, k, b, m in sorted(out, reverse=True)[:14]: print(f'{k[0]:8s} {sp.name(k[1])[:30]:30s} {k[1]:8d} fullest bin {b / 10:.1f} s: {c / n:.0%} of the groups, mean bin {m / n:.1%}')
