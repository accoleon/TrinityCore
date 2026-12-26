#!/usr/bin/env python3
"""orders.py DB:RUN ... - every dispellable aura on a member that took 20 % or more of its health at the first order (loss_pct): seconds it stood, how it ended,
and for those that stood over 2 s each order with its end and what the dispeller was doing (its casts, refusals, distance, cloud)."""
import sys, json, sqlite3, collections, statistics as st
CLOUD = 1309964
q = lambda v, p: sorted(v)[min(len(v)-1, int(p*len(v)))] if v else float('nan')
tot = collections.Counter(); why = collections.Counter(); alls = collections.defaultdict(list)
verbose = '-v' in sys.argv
for arg in [a for a in sys.argv[1:] if a != '-v']:
    p, run = arg.rsplit(':', 1); c = sqlite3.connect(f'file:{p}?mode=ro', uri=True)
    name = dict(c.execute('select guid,name from bot'))
    for ks, i, s, rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by instance_id', (run,)).fetchall():
        healer = c.execute("select guid from keystone_member where keystone_run=? and role='healer'", (ks,)).fetchone()[0]
        ap = {}
        for t, ty, pl in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='dispel' and type in ('applied','ended','cast') order by id", (run, i)):
            d = json.loads(pl)
            if ty == 'applied': ap[d['app']] = dict(t=t, aura=d['aura'], n=d['aura_name'], b=d['target_guid'], end=None, how=None, by=None)
            elif d['app'] in ap:
                x = ap[d['app']]
                if ty == 'cast' and d.get('result') == 'removed' and x['how'] is None: x['how'] = 'dispel'; x['by'] = d['dispeller_guid']; x['end'] = t
                elif ty == 'ended' and x['end'] is None: x['end'] = t; x['how'] = d['why']
        ords = collections.defaultdict(list)
        for t, pl in c.execute("select t,payload from event_row where run_id=? and instance_id=? and subsystem='Group' and feature='controller' and type='order' and payload like '%\"kind\":\"dispel\"%' order by id", (run, i)):
            d = json.loads(pl); ords[d['order_id']].append((t, d))
        for x in ap.values():
            if not x['end']: continue
            o = [(v[0][0], v[-1][0], v[-1][1]) for v in ords.values() if v[0][1]['aura'] == x['aura'] and v[0][1]['target_guid'] == x['b'] and x['t']-60 <= v[0][0] <= x['end']+60 and v[0][1]['reason'] != 'own' and v[0][1]['state'] == 'issued']
            loss = max([z[2]['loss_pct'] for z in o], default=0); x['s'] = (x['end']-x['t'])/1000; x['deadly'] = loss >= 50
            alls[x['n'], x['how']].append(x['s'])
            if x['aura'] != 1239860 and not x['deadly']: continue
            tot['auras'] += 1; tot[x['how']] += 1
            if x['s'] <= 2: continue
            tot['over 2 s'] += 1; tot['over 4 s'] += x['s'] > 4
            for z in o:
                if z[2]['state'] in ('refused', 'expired'): why[z[2]['state'], z[2]['reason']] += 1
            dead = c.execute('select t from damage_taken where guid=? and killed=1 and t between ? and ? order by t', (x['b'], x['t'], x['end']+1500)).fetchone()
            hd = c.execute('select max(t) from damage_taken where guid=? and killed=1 and t<=? and run_id=?', (healer, x['end'], run)).fetchone()[0]
            cl = lambda g: 'IN' if c.execute('select 1 from damage_taken where guid=? and spell=? and t between ? and ? limit 1', (g, CLOUD, x['t']-1100, x['end']+1100)).fetchone() else 'out'
            pos = lambda g, t: c.execute('select x/100.0,y/100.0,z/100.0,hp,max_hp from member_sample where guid=? and t between ? and ? order by abs(t-?) limit 1', (g, t-1500, t+1500, t)).fetchone()
            a, b = pos(healer, x['t']), pos(x['b'], x['t'])
            dist = ((a[0]-b[0])**2+(a[1]-b[1])**2)**.5 if a and b else -1
            x['cloud'] = cl(healer), cl(x['b'])
            print(f"{p.split('/')[-1][:2]} {rt[-8:]} i{i} {(x['t']-s)/1000:.1f} s {x['n']} on {name[x['b']]}{' (healer)' if x['b']==healer else ''} stood {x['s']:.1f} s, {x['how']}{' DIED' if dead else ''}; loss {loss:.0f}%; healer {'dead since %.0f s' % ((x['t']-hd)/1000) if hd and a and not a[3] else ''} {dist:.0f} yd, cloud healer/bearer {'/'.join(x['cloud'])}")
            for f, l, d in o: print(f"      order {(f-x['t'])/1000:.2f}-{(l-x['t'])/1000:.2f} {d['bot']} {d['spell_name']} {d['state']} {d['reason']} try {d['attempt']}")
            if verbose or not o or x['s'] > 4:
                g = healer
                for t, fe, ty, pl in c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? and feature in ('rotation','spacing') order by id", (g, x['t']-1500, x['end'])).fetchall():
                    d = json.loads(pl); w = d.get('what')
                    if ty in ('cast', 'posture') or w in ('fired', 'cast', 'not_cast'): print(f"        {(t-x['t'])/1000:6.2f} {ty} {w} {d.get('gate') or d.get('reason') or ''} {d.get('spell') or ''} -> {d.get('target') or ''}")
print(dict(tot)); print('orders on auras over 2 s:', dict(why))
for k, v in sorted(alls.items()): print(f'{k[0]:28s} {k[1]:8s} n {len(v):4d} median {st.median(v):5.2f} p90 {q(v,.9):5.2f} max {max(v):5.1f} over 4 s {sum(x > 4 for x in v)}')
