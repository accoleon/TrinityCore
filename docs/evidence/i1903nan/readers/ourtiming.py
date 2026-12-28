"""Begin of Nanea's Earthquake (Q) and Volatile Totem (V) and the Flames' strikes (F), s from her first damage, per key."""
import sqlite3,sys,json
for f in sys.argv[1:]:
    d=sqlite3.connect(f'file:{f}?mode=ro',uri=True); print(f)
    ev=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where subsystem='Combat' and feature='timeline' and type='enemy_cast_begin'") ]
    for n,(i,s0) in enumerate(d.execute('select instance_id,max(started_ms) from keystone_run group by 1 order by 1').fetchall()):
        b=d.execute("select min(t) from damage_done x join unit u on u.id=x.target where x.instance_id=? and u.entry=244889 and x.amount>0 and t>?",(i,s0)).fetchone()[0]
        if not b: continue
        r=[(t,{1296722:'Q(',1309925:'V('}[p['spell']]) for t,p in ev if p.get('instance_id')==i and p['spell'] in(1296722,1309925) and t>b-5000]
        l=0
        for t, in d.execute('select t from damage_taken where instance_id=? and spell=1309931 order by t',(i,)):
            if t-l>600: r.append((t,'F'))
            l=t
        for t, in d.execute('select distinct t/300*300 from damage_taken where instance_id=? and spell=1247366 order by t',(i,)): r.append((t,'Q)'))
        print(chr(97+n),' '.join('%s%.1f'%(a,(t-b)/1000) for t,a in sorted(r)))
