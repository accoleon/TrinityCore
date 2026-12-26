"""cases.py DB RUN: per Fractured Shivercore 244759: its distance from the Sentinel of Winter each 2 s of its life, the tank's `at` orders meanwhile, and who fought it."""
import sqlite3,sys,json,math,collections
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
for i,s in d.execute('select instance_id,started_ms from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
    e=d.execute('select opened_ms,ended_ms from encounter where run_id=? and instance_id=? and encounter_id=3208 and opened_ms>=?',(run,i,s)).fetchone()
    if not e: continue
    a=e[0]; B=d.execute("select t,c.x/100.0,c.y/100.0,spell from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 order by t",(run,i)).fetchall()
    tank=d.execute("select guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and instance_id=? and role='tank'",(run,i)).fetchone()[0]
    O=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and guid=? and type='order' and payload like '%\"kind\":\"tank\"%'",(run,i,tank))]
    for u,b,x,y,en,by,g in d.execute("select u.id,begin_ms,coalesce(end_x,begin_x),coalesce(end_y,begin_y),end_ms,end_by,u.guid from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244759 order by begin_ms,u.id",(run,i)).fetchall():
        yd=lambda t:round(math.hypot(*(lambda p:(p[1]-x,p[2]-y))(min(B,key=lambda q:abs(q[0]-t)))))
        tr=[yd(t) for t in range(b,en+1,2000)]
        print('i%d'%i,'born %.1f lived %.1f'%((b-a)/1000,(en-b)/1000),by,'at (%.0f,%.0f)'%(x,y),'yards each 2 s',tr,'at death',round(math.hypot(*(lambda p:(p[1]-x,p[2]-y))(min(B,key=lambda q:abs(q[0]-en)))),1))
    for t,p in O:
        if p.get('role')=='at' and p['state'] in('issued','fired','cancelled'): print('      %.1f'%((t-a)/1000),p['state'],p['reason'],'beside',p.get('beside_guid'),'(%.0f,%.0f)'%(p.get('x',0),p.get('y',0)),p.get('spell_name'))
