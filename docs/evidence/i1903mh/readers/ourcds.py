#!/usr/bin/env python3
"""ourcds.py OUT.json DB:RUNS ...: logcds.py's table for the stored parties of the same group (telemetry databases)."""
import sys, json, collections as C
from logcds import mpc, cd, waves, spans
SPECS = {250, 65, 261, 71, 262}
res = []
for spec in sys.argv[2:]:
    o = mpc.Ours(spec)
    for P in o.parties():
        if {m['spec_id'] for m in P.members.values()} != SPECS: continue
        t0 = P.start; f = lambda t: (t - t0) / 1000
        comp = o.q("select min(t) from event where run_id=? and type='keystone_complete' and guid in (%s)" % ','.join(map(str, P.members)), P.run)[0][0]
        end = min(v for v in (comp, P.last) if v); life = {}; seen = C.defaultdict(list); fight = 0.0; prev = None
        for g in P.members:
            for x in mpc.our_damage(P, g, t0, end): seen[str(x[4]) + '.' + str(x[5])].append((f(x[0]), x[2]))
        # a creature met again after a wipe (30 s without a hit) is a new one
        for k, v in seen.items():
            v.sort(); n = 0; s = v[0][0]; l = s; d = 0
            for t, a in v:
                if t - l > 30:
                    life[k + f'#{n}'] = [s, l, d]; n += 1; s = t; d = 0
                l = t; d += a
            life[k + f'#{n}'] = [s, l, d]
        allt = sorted(t for v in seen.values() for t, a in v)
        for a, b in zip(allt, allt[1:]):
            if b - a <= 5: fight += b - a
        bosses = {241812, 241813, 246404}
        enc = [(f(a), f(b), n) for n, a, b in o.q("select name,opened_ms,ended_ms from encounter where run_id=? and instance_id=? and opened_ms>=?", P.run, P.instance, t0)]
        inboss = lambda t: any(a <= t <= b for a, b, n in enc)
        w = waves([(v[0], k, False) for k, v in life.items() if v[2] > 200000]); uses = []
        for g, m in P.members.items():
            last = {}
            rows = mpc.dedupe_casts(mpc.our_casts(P, g, t0, end, ('rotation', 'heal', 'cooldown', 'item', 'lust')))
            for t, a, src, d in rows:
                t = f(t)
                if src in ('trinket', 'consumable'):
                    if d.get('category') in ('food', 'drink'): continue
                    name = src + ':' + str(d.get('name'))
                elif cd(a) < 30: continue
                else: name = str(a)
                if a in last and t - last[a] < 1.5: continue
                pw = [x for x in w if x[0] <= t + 0.5]; x = pw[-1] if pw else [0, 0, 0, 0]; nw = next((y for y in w if y[0] > t + 0.5), None)
                left = [z[1] - t for z in life.values() if z[0] <= t <= z[1]]
                uses.append(dict(cls=m['spec'].split('-')[0], spec=m['spec'].split('-')[-1], spell=a, name=name, t=round(t, 1), pull=w.index(x) + 1 if pw else 0, at=round(t - x[0], 1), alive=len(left), boss=inboss(t),
                                 next_in=round(nw[0] - t, 1) if nw else None, next_n=nw[1] if nw else 0, gap=round(t - last[a], 1) if a in last else None, left=round(max(left), 1) if left else 0))
                last[a] = t
        res.append(dict(run=f'{o.label}:{P.run}:{P.suffix}', level=P.level, end=f(end), fight=fight, wipes=len(P.wipes), waves=w, uses=uses, enc=enc, fights=spans(life), life=list(life.values())))
        print(o.label, P.run, P.suffix, P.level, round(f(end)), round(fight), 'wipes', len(P.wipes), 'enc', [(round(a), n) for a, b, n in enc], len(uses), flush=True)
json.dump(res, open(sys.argv[1], 'w'))
