#!/usr/bin/env python3
"""window.py DB:RUN - per key: the window from the clock's start to the end of the last fight a Glacial Revenant was in, its deaths with the killing spell and
the share of Cryo Surge in the damage of the last 4 s, and how many Revenants fought."""
import sys, sqlite3, collections
db, run = sys.argv[1].rsplit(':', 1); run = int(run)
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
clean = 0; cryo = 0
for kid, i, route, t0 in c.execute('select id,instance_id,route,started_ms from keystone_run where run_id=? order by instance_id', (run,)).fetchall():
    R = c.execute('select c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241876', (run, i)).fetchall()
    last = max((max(a, b or a) for a, b in R), default=t0)
    names = dict(c.execute('select guid,name from keystone_member where keystone_run=?', (kid,)))
    K = c.execute('select t,guid,spell from damage_taken where run_id=? and instance_id=? and killed=1 order by t', (run, i)).fetchall()
    out = []; top = 0
    for t, g, s in K:
        if g not in names or t > last: continue
        S = collections.Counter()
        for sp, d in c.execute('select spell,health_removed+absorbed from damage_taken where run_id=? and instance_id=? and guid=? and t between ? and ?', (run, i, g, t-4000, t)): S[sp] += d or 0
        lead = S.most_common(1)[0][0] == 1239871; top += lead
        out.append(f"{(t-t0)/1000:.0f} s {names[g]} by {s}, Cryo Surge {100*S[1239871]/max(1, sum(S.values())):.0f}%{' LARGEST' if lead else ''}")
    late = sum(t > last and g in names for t, g, s in K)
    clean += not out; cryo += top
    print(f"i{i} {route}: {len(R)} Revenant fights, window to {(last-t0)/1000:.0f} s, {len(out)} deaths inside, {late} after | " + '; '.join(out))
print(f'keys without a death in the window {clean}; deaths with Cryo Surge as the largest share {cryo}')
