#!/usr/bin/env python3
"""blowwho.py DB:RUN ... - the heals for a timed blow cast before an ordered dispel that failed: on whom, against what."""
import sqlite3,json,collections,sys
C=collections.Counter()
for f,run in [a.rsplit(":",1) for a in sys.argv[1:]]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    nm=dict(c.execute('select guid,name from bot'))
    O=collections.defaultdict(list)
    for i,t,g,pl in c.execute("select instance_id,t,guid,payload from event_row where run_id=? and subsystem='Group' and feature='controller' and type='order' and payload like '%\"kind\":\"dispel\"%' order by id",(run,)):
        d=json.loads(pl);O[i,d['order_id']].append((t,g,d))
    for (i,_),v in O.items():
        if v[0][2]['reason']=='own' or v[0][2]['loss_pct']<40: continue
        acc=next((t for t,g,d in v if d['state']=='accepted'),None); fire=next((t for t,g,d in v if d['state']=='fired'),None)
        if not acc: continue
        end=fire or v[-1][0]; g=v[0][1]; b=v[0][2]['target_guid']
        for t,pl in c.execute("select t,payload from event_row where guid=? and t between ? and ? and feature='rotation' and type='blow_heal' order by id",(g,acc+20,end)):
            d=json.loads(pl)
            if d['what']=='drops_cast': continue
            own=c.execute("select payload from event_row where instance_id=? and t between ? and ? and payload like '%\"kind\":\"blow\"%' and guid=? order by id desc limit 1",(i,t-6000,t+50,g)).fetchone()
            tank=c.execute("select role from keystone_member where name=?",(d['target'],)).fetchone()
            C[d['what'],'on the bearer' if d['target']==nm[b] else 'on another', tank and tank[0], 'failed' if not fire else 'fired'] += 1
            print(f,i,round((t-acc)/1000,2),d['what'],'loss',round(v[0][2]['loss_pct']),d['spell'],'cast_ms',d['cast_ms'],'land',d['land_in_ms'],'short',round(d.get('short',0)/1e4),'heals',round(d['heals']/1e4),'hp',round(d['hp_pct']),'ON BEARER' if d['target']==nm[b] else 'other', tank, 'failed' if not fire else 'fired')
for k,n in C.most_common(): print(n,*k)
