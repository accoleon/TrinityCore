#!/usr/bin/env python3
"""readyat.py DB:RUN ... - for the first deaths with the ability on top: the bearer's or neighbour's part, what the defensive rule had ready and its last word,
known hits, and the maximum health against its usual, median and highest value."""
import sys, json, collections
from deaths import deaths, HIT
C = collections.Counter()
for a in sys.argv[1:]:
    f = a.split(':')
    for d in deaths(f[0], int(f[1]), *(map(int, f[2].split("-")) if len(f) > 2 else (600, 1400))):
        if not d['top'] or d['top'][0][0][0] != HIT: continue
        c, t0, g = d['c'], d['t'], d['g']; run = d['run']
        own = {json.loads(p)['app'] for p, in c.execute("select payload from event_row where run_id=? and instance_id=? and feature='dispel' and type='applied' and t between ? and ?", (run, d['i'], t0-10000, t0)) if json.loads(p)['aura'] == 1239860 and json.loads(p)['target_guid'] == g}
        done = {json.loads(p)['app'] for p, in c.execute("select payload from event_row where run_id=? and instance_id=? and feature='dispel' and type='ended' and t between ? and ?", (run, d['i'], t0-10000, t0-4000))}
        n = len(own-done); part = 'two or more own auras' if n > 1 else 'one own aura' if n else 'neighbour'; C[part] += 1
        H = c.execute("select type,payload,t from event_row where run_id=? and guid=? and feature='controller' and type like 'defensive%' and t between ? and ? order by id", (run, g, t0-5000, t0)).fetchall()
        hold = [json.loads(p) for ty, p, t in H if ty == 'defensive_hold']
        press = [(round((t-t0)/1000, 1), json.loads(p)['spell']) for t, p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='rotation' and type='defensive_order' and t between ? and ? order by id", (run, g, t0-5000, t0))]
        m = sorted(x for x, in c.execute('select max_hp from damage_taken where run_id=? and instance_id=? and guid=?', (run, d['i'], g)) if x)
        L = [h[7] for h in d['H']]
        w = hold[-1] if hold else {}
        C['nothing ready'] += w.get('ready') == 0; C['said ready'] += bool(w.get('ready'))
        print(f"{d['db']} i{d['i']} {d['x']:.0f} s {d['name'][0]}/{d['name'][1]} {part}; pressed {press}; last hold: ready {w.get('ready')} why {w.get('why')} held {w.get('held')} ahead {round(w.get('ahead_pct', 0))}%; maximum health at death / median / highest {L[-1]//1000}k {m[len(m)//2]//1000}k {m[-1]//1000}k = {100*L[-1]//m[-1]}% of the highest")
print(dict(C))
