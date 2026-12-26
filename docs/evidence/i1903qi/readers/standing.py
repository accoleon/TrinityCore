#!/usr/bin/env python3
"""standing.py DB:RUN ... - for each first death with the ability on top: every bearer's aura in the 12 s before, the victim's distance to it,
the dispel orders and casts of the party, and the victim's own movement."""
import sys, json
from deaths import deaths, HIT
AURA = 1239860
def pos(c, run, g, t):
    r = c.execute('select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1', (run, g, t-700, t+700, t)).fetchone()
    return r and (r[0]/100, r[1]/100)
def yd(a, b): return ((a[0]-b[0])**2+(a[1]-b[1])**2)**.5 if a and b else -1
if __name__ == '__main__':
    for a in sys.argv[1:]:
        f = a.split(':')
        for d in deaths(f[0], int(f[1]), *(map(int, f[2].split("-")) if len(f) > 2 else (600, 1400))):
            if not d['top'] or d['top'][0][0][0] != HIT: continue
            c, t0 = d['c'], d['t']; nm = {g: f"{n[0][:9]}/{n[1]}" for g, n in d['nm'].items()}; run = d['run']
            print(f"\n== {d['db']} i{d['i']} {d['rt']} {d['x']:.1f} victim {nm.get(d['g'])}")
            ev = [(t, ty, json.loads(p)) for t, ty, p in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='dispel' and t between ? and ? order by id", (run, d['i'], t0-14000, t0+6000))]
            end = {e['app']: (t, e['why']) for t, ty, e in ev if ty == 'ended'}
            for t, ty, e in ev:
                if ty == 'applied' and e['aura'] == AURA and t <= t0:
                    x = end.get(e['app']); to = min(x[0] if x else t0, t0)
                    dist = [f"{yd(pos(c, run, d['g'], u), pos(c, run, e['target_guid'], u)):.0f}" for u in range(t, to+1, 500)]
                    print(f"  aura on {nm.get(e['target_guid'])} from {(t-t0)/1000:.1f} to {(x[0]-t0)/1000 if x else 99:.1f} {x and x[1]}; victim's yd each 0.5 s: {' '.join(dist)}")
                if ty == 'cast': print(f"  dispel cast {(t-t0)/1000:.1f} {nm.get(e['dispeller_guid'])} {e['spell']} on {nm.get(e['target_guid'])} aura {e['aura']} {e['result']}")
            for t, g, fe, ty, p in c.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and (payload like '%ispel%' or payload like '%1239860%') and feature!='dispel' order by id", (run, d['i'], t0-9000, t0)):
                print(f"   {(t-t0)/1000:.1f} {nm.get(g, g)} {fe}.{ty} {p[:260]}")
