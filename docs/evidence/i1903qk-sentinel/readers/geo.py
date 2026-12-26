"""geo.py DB RUN: per order that brings the boss beside a core: core, boss and tank as it is issued, the spot, the boss as it is closed, both distances."""
import sqlite3,sys,json,math
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
for i, in d.execute("select distinct instance_id from encounter where run_id=? and encounter_id=3208",(run,)).fetchall():
    a=d.execute('select opened_ms from encounter where run_id=? and instance_id=? and encounter_id=3208',(run,i)).fetchone()[0]
    B=d.execute("select t,c.x/100.0,c.y/100.0,spell from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 order by t",(run,i)).fetchall()
    tank=d.execute("select guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and instance_id=? and role='tank'",(run,i)).fetchone()[0]
    T=d.execute("select t,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t>=? order by t",(run,tank,a)).fetchall()
    C={g:(x,y) for g,x,y in d.execute("select u.low,begin_x,begin_y from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244759",(run,i))}
    at=lambda L,t:min(L,key=lambda q:abs(q[0]-t))[1:3]
    f=lambda p:'(%.0f,%.0f)'%p
    ds=lambda p,q:math.hypot(p[0]-q[0],p[1]-q[1])
    op={}
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and payload like '%beside_guid%' order by t",(run,i)):
        p=json.loads(p)
        if p['state']=='issued': op[p['order_id']]=(t,p)
        elif p['state'] in('cancelled','expired','refused') and p['order_id'] in op:
            t0,q=op.pop(p['order_id']); c=C.get(q['beside_guid']); s=(q.get('spot_x',q.get('x',0)),q.get('spot_y',q.get('y',0)))
            if not c: continue
            b0,t_0,b1,t1=at(B,t0),at(T,t0),at(B,t),at(T,t)
            print('i%d %.1f-%.1f core'%(i,(t0-a)/1000,(t-a)/1000),f(c),'boss',f(b0),'%.1f'%ds(b0,c),'tank',f(t_0),'spot',f(s),'%.1f from core'%ds(s,c),'-> boss',f(b1),'%.1f'%ds(b1,c),'tank',f(t1),'%.1f from boss'%ds(b1,t1),p['reason'])
