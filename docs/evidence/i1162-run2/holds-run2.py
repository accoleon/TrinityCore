#!/usr/bin/env python3
"""Item 1162 run 2: Travel.door.cut holds over 10 s per party (item 1160 holds.py rule: a member's cuts on one door spawn
with gaps <= 10 s form a cluster; the hold runs from its first cut to the member's next row more than 2 yd from the
last cut's position). Prints party, door spawn, bot, start minute, hold seconds, cut rows, motion types of the cluster's
cut rows (0 idle, 5 chase, 8 point, 14 follow-type per MovementGeneratorType), via, and the party summary.
holds-run2.py <events.sqlite>"""
import sqlite3, sys, json, collections
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
q = lambda s, a=(): c.execute(s, a).fetchall()
for g in sorted({r[0] for r in q("select json_extract(payload,'$.group') from event where feature='run' and type='enter' and json_extract(payload,'$.what')='start'")}):
    t0 = q("select min(t) from event where feature='run' and type='enter' and json_extract(payload,'$.group')=?", (g,))[0][0]
    mem = [r[0] for r in q("select distinct guid from event where feature='run' and type='enter' and json_extract(payload,'$.what')='member' and json_extract(payload,'$.group')=?", (g,))]
    if not mem: continue
    ml = ','.join(map(str, mem)); names = dict(q("select guid,name from bot where guid in (%s)" % ml))
    end = q("select max(t) from event where guid in (%s) and map=33" % ml)[0][0]
    rows = q("select guid, json_extract(payload,'$.door_spawn'), t, json_extract(payload,'$.motion'), json_extract(payload,'$.via') from event where t>=? and t<=? and feature='door' and type='cut' and guid in (%s) order by guid,2,t" % ml, (t0, end))
    spans, cur = [], None
    for gu, d, t, m, v in rows:
        if cur and cur['g'] == gu and cur['d'] == d and t - cur['b'] <= 10000:
            cur['b'] = t; cur['n'] += 1; cur['m'][m] += 1; cur['v'].add(v)
        else:
            if cur: spans.append(cur)
            cur = dict(g=gu, d=d, a=t, b=t, n=1, m=collections.Counter({m: 1}), v={v})
    if cur: spans.append(cur)
    out = []
    for s in spans:
        p = q("select x,y from event where guid=? and t=? and x is not null limit 1", (s['g'], s['b']))
        nx = q("select t from event where guid=? and t>? and map=33 and ((x-?)*(x-?)+(y-?)*(y-?))>4 order by t limit 1", (s['g'], s['b'], p[0][0], p[0][0], p[0][1], p[0][1])) if p else []
        s['h'] = ((nx[0][0] if nx else s['b']) - s['a']) / 1000.0
        s['open'] = not nx
        out.append(s)
    big = [s for s in out if s['h'] > 10]
    print(f"== {g}: clusters {len(out)}, over 10 s {len(big)}, longest {max([s['h'] for s in out], default=0):.1f} s")
    for s in sorted(big, key=lambda s: -s['h']):
        print(f"   door {s['d']} {names.get(s['g'])} at minute {(s['a']-t0)/60000:.1f}: {s['h']:.1f} s{' (to the window end)' if s['open'] else ''}, cuts {s['n']}, motion {dict(s['m'])}, via {sorted(s['v'])}")
