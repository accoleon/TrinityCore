#!/usr/bin/env python3
"""party.py OUT.json DB:RUN ...: per keystone party the life of each creature (first to last hit), the members' deaths, the encounters and every
`Group.pull.leftover|chain|capacity|pull|walk_plan` row, in seconds from the key's start. LOGCDS names the directory of i1903mh's logcds.py."""
import sys, os, json, collections as C
sys.path.insert(0, os.environ['LOGCDS'])
sys.argv, args = sys.argv[:1], sys.argv[1:]
from logcds import mpc
res = []
for spec in args[1:]:
    o = mpc.Ours(spec)
    for P in o.parties():
        t0 = P.start; f = lambda t: (t - t0) / 1000
        gs = ','.join(map(str, P.members))
        comp = o.q("select min(t) from event where run_id=? and type='keystone_complete' and guid in (%s)" % gs, P.run)[0][0]
        end = min(v for v in (comp, P.last) if v)
        seen = C.defaultdict(list); life = []
        for g in P.members:
            for x in mpc.our_damage(P, g, t0, end): seen[str(x[4]) + '.' + str(x[5])].append((f(x[0]), x[2]))
        for k, v in seen.items():
            v.sort(); s = l = v[0][0]; d = 0; hits = []
            for t, a in v + [(1e9, 0)]:
                if t - l > 30:
                    if d > 200000: life.append([k, s, l, d, hits])
                    s = t; d = 0; hits = []
                l = t; d += a; hits.append([round(t, 1), a])
        enc = [(f(a), f(b), n) for n, a, b in o.q("select name,opened_ms,ended_ms from encounter where run_id=? and instance_id=? and opened_ms>=?", P.run, P.instance, t0)]
        rows = [(round(f(t), 2), ty, json.loads(p)) for t, ty, p in o.q("select t,type,payload from event where run_id=? and subsystem='Group' and feature='pull' and type in ('leftover','chain','capacity','pull','walk_plan') and t between ? and ? and guid in (%s) order by id" % gs, P.run, t0, end)]
        rows = [r for r in rows if r[2].get('result') not in ('member_wait', 'incoming', 'ahead', 'learn')]
        dead = [(round(f(t), 1), g) for t, g in o.q("select t,guid from event where run_id=? and t between ? and ? and guid in (%s) and type='died' order by t" % gs, P.run, t0, end)]
        specs = [m['spec_id'] for m in P.members.values()]
        res.append(dict(run=f'{o.label}:{P.run}:{P.suffix}', level=P.level, end=f(end), specs=specs, life=life, enc=enc, rows=rows, dead=dead, wipes=len(P.wipes)))
        print(res[-1]['run'], P.level, round(f(end)), len(life), len(rows), 'dead', len(dead), specs, flush=True)
json.dump(res, open(args[0], 'w'))
