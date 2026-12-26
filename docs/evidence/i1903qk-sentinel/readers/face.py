import sqlite3,sys,math
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
for i,a in d.execute("select instance_id,opened_ms from encounter where run_id=? and encounter_id=3208 order by 1",(run,)).fetchall():
    tank=d.execute("select guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and instance_id=? and role='tank'",(run,i)).fetchone()[0]
    by={}
    for x,y,b in d.execute("select begin_x,begin_y,begin_ms from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244759",(run,i)): by.setdefault(b//1000,[]).append((x,y,b))
    for L in by.values():
        t=L[0][2]
        o=[]
        for back in (5000,4000,2500,1000):
            B=d.execute("select c.x/100.0,c.y/100.0,spell from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=244100 order by abs(t-?) limit 1",(run,i,t-back)).fetchone(); T=d.execute("select x/100.0,y/100.0 from member_sample where run_id=? and guid=? order by abs(t-?) limit 1",(run,tank,t-back)).fetchone()
            o.append('B(%.0f,%.0f)T(%.0f,%.0f) %3.0f deg'%(B[0],B[1],T[0],T[1],math.degrees(math.atan2(T[1]-B[1],T[0]-B[0]))))
        print('i%d %.0f'%(i,(t-a)/1000),' | '.join(o),'cores',[('%.0f,%.0f'%c[:2],round(math.hypot(c[0]-B[0],c[1]-B[1]),1)) for c in L])
