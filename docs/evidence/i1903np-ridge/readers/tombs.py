# life of every Glacial Tomb by its distance to the tank as it is set. usage: tombs.py DB:RUN ...
import sys,sqlite3,collections as C,statistics as S
A=[]
for a in sys.argv[1:]:
    db,run=a.split(':'); run=int(run); d=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
    for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=?",(run,)).fetchall():
        M=d.execute("select m.guid,m.role,m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=?",(run,inst)).fetchall(); tank=[m[0] for m in M if m[1]=='tank'][0]
        for u,t0,t1,x,y in d.execute("select c.unit,min(c.t),max(c.t),c.x,c.y from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 and c.hp>0 group by c.unit",(run,inst)).fetchall():
            pos=lambda g:d.execute("select x,y,hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,t0)).fetchone()
            P={m[0]:pos(m[0]) for m in M}; k=P[tank]
            if not k: continue
            who=min((m for m in M if P[m[0]]),key=lambda m:(P[m[0]][0]-x)**2+(P[m[0]][1]-y)**2)
            near=sum(1 for m in M if m[0]!=who[0] and P[m[0]] and ((P[m[0]][0]-x)**2+(P[m[0]][1]-y)**2)**.5<1500)
            A.append((((x-k[0])**2+(y-k[1])**2)**.5/100,(t1-t0)/1000,who[2],near,f"{route} {inst} {(t0-st)/1000:.0f}"))
for lo,hi in((0,8),(8,20),(20,35),(35,60),(60,999)):
    v=[z for z in A if lo<=z[0]<hi]
    if v: print(f"{lo}-{hi} yd: n {len(v)} life median {S.median(z[1] for z in v):.1f} mean {S.mean(z[1] for z in v):.1f} over 8 s {sum(z[1]>8 for z in v)}  by spec {dict(C.Counter(z[2] for z in v if z[1]>8))}")
c=C.defaultdict(lambda:[0,0])
for z in A: c[z[2]][0]+=z[1]; c[z[2]][1]+=1
print('seconds held by spec',{k:(round(v[0]),v[1]) for k,v in c.items()})
