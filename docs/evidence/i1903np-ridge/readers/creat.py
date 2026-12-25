# distance to the tank and health of every fighting creature. usage: creat.py DB RUN INST A B STEP
import sqlite3,sys
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run,inst=int(sys.argv[2]),int(sys.argv[3]); a,b,s=map(float,sys.argv[4:7])
st=d.execute("select started_ms from keystone_run where run_id=? and instance_id=?",(run,inst)).fetchone()[0]
tank=d.execute("select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=? and role='tank'",(run,inst)).fetchone()[0]
t=a
while t<=b:
    k=d.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,tank,st+t*1000)).fetchone(); seen={}
    for u,n,x,y,hp,mh,sp in d.execute("select c.unit,u.name,c.x,c.y,c.hp,c.max_hp,c.spell from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and c.t between ? and ? order by c.t",(run,inst,st+t*1000-1600,st+t*1000)): seen[u]=(n,x,y,hp,mh,sp)
    print(f"{t:.0f} tank {k[0]//100},{k[1]//100}: "+' | '.join(f"{n[:9]}{'' if n!='Glacial Tomb' else ''} {((x-k[0])**2+(y-k[1])**2)**.5/100:.0f}yd {100*hp//max(1,mh)}%{' c'+str(sp) if sp else ''}" for n,x,y,hp,mh,sp in seen.values() if hp)); t+=s
