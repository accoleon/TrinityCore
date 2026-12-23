#!/usr/bin/env python3
"""beside.py SPEC CHILD NOTBESIDE: for the logged hit groups of CHILD with none of NOTBESIDE within 150 ms, how often each other spell hits or is cast within 100 ms before to 50 ms after, against
the share of random moments (each group's time shifted by 2 s) with the same."""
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
sp = mpc.Spells(); hit, rnd, n = C.Counter(), C.Counter(), 0; dt = C.defaultdict(list)
for rid, r, end in refs():
    me = [a for a, p in r.players().items() if p['spec'] == spec]
    if not me: continue
    sp.names.update({k: x for k, x in r.master()[1].items() if x}); ev = C.defaultdict(list)
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] == 'damage' and e.get('sourceID') in me: ev[('hit', e['abilityGameID'])].append(r.fs(e['timestamp']))
    for ty in ('Casts', 'Buffs'):
        for e in r.events(ty, 'Friendlies', 0, end, check=False):
            if e.get('sourceID') in me: ev[(e['type'], e['abilityGameID'])].append(r.fs(e['timestamp']))
    for v in ev.values(): v.sort()
    for t in groups(ev[('hit', child)]):
        if any(near(ev[('hit', p)], t, .15, .15) for p in no): continue
        n += 1
        for k, v in ev.items():
            if near(v, t, .1, .05):
                hit[k] += 1; i = bisect.bisect_left(v, t - .1); dt[k].append(v[i] - t)
            if near(v, t + 2, .1, .05): rnd[k] += 1
print(n, 'groups')
for k, c in sorted(hit.items(), key=lambda x: -(x[1] - rnd[x[0]]))[:22]: print(f'{k[0]:16s} {sp.name(k[1])[:32]:32s} {k[1]:8d} beside {c / n:.0%} shifted {rnd[k] / n:.0%} offset ms {sorted(dt[k])[len(dt[k]) // 2] * 1000:.0f}')
