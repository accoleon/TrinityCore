#!/usr/bin/env python3
"""deaths.py DB:RUN[:FROM-TO] ... - first deaths of a cluster (no death in the 20 s before) with an ability's share of the last 4 s."""
import sys, sqlite3, collections
HIT, NPC = 1239871, 241876
D = collections.defaultdict
def deaths(p, run, lo=600, hi=1400):
    c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
    for ks, i, s, rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by id', (run,)).fetchall():
        nm = {g: (n, sp) for g, n, sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?', (ks,))}
        usual = {}
        for g in nm:
            v = sorted(m for m, in c.execute('select max_hp from damage_taken where run_id=? and instance_id=? and guid=?', (run, i, g)) if m)
            usual[g] = v[len(v)//2] if v else 1
        last = -99
        for t, g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 order by t', (run, i)).fetchall():
            x = (t-s)/1000; first = x-last > 20; last = x
            if not first or not lo <= x <= hi: continue
            H = c.execute('select d.t,d.spell,u.name,d.source,d.health_removed,d.absorbed,d.hp,d.max_hp from damage_taken d left join unit u on u.id=d.source where run_id=? and instance_id=? and d.guid=? and t between ? and ? order by t', (run, i, g, t-4000, t)).fetchall()
            S = D(int)
            for h in H: S[h[1], h[2]] += (h[4] or 0)+(h[5] or 0)
            top = sorted(S.items(), key=lambda a: -a[1])
            yield dict(db=p.split('/')[-1][:2], run=run, i=i, rt=rt, x=x, t=t, g=g, name=nm.get(g, ('?', 0)), usual=usual.get(g, 1), H=H, top=top, c=c, s=s, nm=nm)
if __name__ == '__main__':
    n = cryo = 0
    for a in sys.argv[1:]:
        f = a.split(':'); lo, hi = map(int, f[2].split('-')) if len(f) > 2 else (600, 1400)
        for d in deaths(f[0], int(f[1]), lo, hi):
            n += 1; is_c = d['top'] and d['top'][0][0][0] == HIT; cryo += bool(is_c); u = d['usual']
            if not is_c: continue
            H = d['H']; mine = [h for h in H if h[1] == HIT]
            print(f"\n{d['db']} i{d['i']} {d['rt']} {d['x']:.1f} s {d['name']} usual max {u} max at death {100*H[-1][7]//u}% | casters {len({h[3] for h in mine})} hits {len(mine)} | "+', '.join(f'{k[1]} {k[0]} {100*v//u}%' for k, v in d['top'][:5]))
            print('   ', ' '.join(f"{(h[0]-d['t'])/1000:.1f}:{'C%d' % (h[3] % 1000) if h[1] == HIT else h[1]}={100*((h[4] or 0)+(h[5] or 0))//u}({100*h[6]//h[7] if h[7] else 0}%)" for h in H))
            c = d['c']
            au = c.execute('select t,spell,what,stacks,duration_ms from member_aura where run_id=? and guid=? and t between ? and ? order by t', (d['run'], d['g'], d['t']-12000, d['t'])).fetchall()
            print('    auras', ' '.join(f"{(t-d['t'])/1000:.1f}:{'+-~'[w] if w is not None and w < 3 else w}{sp}x{st}" for t, sp, w, st, du in au)[:900])
            hl = c.execute('select t,spell,effective,absorbed,h.guid from heal_done h join unit u on u.id=h.target where run_id=? and instance_id=? and u.low=? and u.entry=0 and t between ? and ? order by t', (d['run'], d['i'], d['g'], d['t']-4000, d['t'])).fetchall()
            print('    healed', ' '.join(f"{(h[0]-d['t'])/1000:.1f}:{h[1]}={100*(h[2] or 0)//u}" for h in hl)[:500])
    print('first deaths', n, 'with the ability on top', cryo)
