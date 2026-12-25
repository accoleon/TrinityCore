# our tank at each Avatar of Determination: when creatures join after it, what the chain decided, the Avatar's life. usage: ourpulls.py DB RUN [v]
import sqlite3,sys,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); vb=len(sys.argv)>3; n=late=0; S=[]
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    cc=d.execute("select c.begin_ms,c.end_ms,u.name,u.entry,u.id from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry not in (246591) and u.guid like 'Creature%' order by 1",(run,inst)).fetchall()
    for a,z,nm,en,u in cc:
        if en!=241869: continue
        z=z or a; late_=[(round((s-a)/1000),x[:16]) for s,_,x,e,q in cc if a+12000<s<z-1000 and e!=246591 and q!=u]
        ch=[(round((t-a)/1000),json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' and t between ? and ?",(run,inst,a+3000,z))]
        b=[(t,p.get('pull'),p.get('reason') or p.get('why')) for t,p in ch if p['result']=='begin']
        n+=1; late+=bool(late_); S.append((z-a)/1000)
        print(route,inst,f"Avatar at {(a-st)/1000:.0f} lives {(z-a)/1000:.0f} s | joined later {len(late_)} from {late_[0] if late_ else None} | chain begins {b}")
print('fights',n,'with later pulls',late,'median life',sorted(S)[len(S)//2])
