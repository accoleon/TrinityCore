#!/usr/bin/env python3
"""deathlist.py DB:RUN - every death until the last fight with a Glacial Revenant ends: second, member, killing spell, the three largest shares of the last 4 s,
the dispellable auras on the member and how long each stood, the healer's state, and what the defensive rule had ready (its last hold, the presses before)."""
import collections, json, sqlite3, sys
db, run = sys.argv[1].rsplit(':', 1); c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
clean = keys = late = 0
for ks, i, s, rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by instance_id', (run,)).fetchall():
    keys += 1
    F = [max(a, b or a) for a, b in c.execute('select c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241876', (run, i))]
    last = max(F, default=s)
    who = {g: (n, r) for g, n, r in c.execute('select guid,name,role from keystone_member where keystone_run=?', (ks,))}
    healer = next(g for g, (n, r) in who.items() if r == 'healer')
    A = {}
    for t, ty, pl in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='dispel' and type in ('applied','ended') order by id", (run, i)):
        d = json.loads(pl)
        if ty == 'applied': A[d['app']] = [d['target_guid'], d['aura_name'], t, None]
        elif d['app'] in A: A[d['app']][3] = t
    D = [(t, g, sp) for t, g, sp in c.execute('select t,guid,spell from damage_taken where run_id=? and instance_id=? and killed=1 order by t', (run, i)) if g in who and s <= t <= last]
    clean += not D
    print(f'== i{i} {rt}: window to {(last-s)/1000:.0f} s, {len(D)} deaths')
    for t, g, sp in D:
        S = collections.Counter()
        for x, d in c.execute('select spell,health_removed+absorbed from damage_taken where run_id=? and instance_id=? and guid=? and t between ? and ?', (run, i, g, t-4000, t)): S[x] += d or 0
        al = [(n, round((t-a)/1000, 1)) for b, n, a, e in A.values() if b == g and a <= t and (e is None or e >= t-300)]
        late += any(x > 4 for n, x in al)
        h = c.execute('select hp from member_sample where guid=? and t<=? order by t desc limit 1', (healer, t)).fetchone()
        H = [json.loads(p) for p, in c.execute("select payload from event_row where run_id=? and guid=? and type='defensive_hold' and t between ? and ? order by id", (run, g, t-5000, t))]
        P = [(round((x-t)/1000, 1), json.loads(p).get('spell')) for x, p in c.execute("select t,payload from event_row where run_id=? and guid=? and type='defensive_order' and t between ? and ? order by id", (run, g, t-8000, t))]
        w = H[-1] if H else {}
        print(f"   {(t-s)/1000:.0f} s {who[g][0]} ({who[g][1]}) by {sp}; {', '.join(f'{x} {100*d/max(1, sum(S.values())):.0f}%' for x, d in S.most_common(3))}; auras {al or 'none'}; healer {'up' if h and h[0] else 'DEAD'}; ready {w.get('ready')} held '{w.get('held')}' why {w.get('why')}; pressed {P}")
print(f'{clean} of {keys} keys without a death in the window; deaths under a dispellable aura that had stood over 4 s: {late}')
