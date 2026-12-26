# the keys of 24460440: which creatures are beyond 8 yd of the tank 0, 2, 4 and 6 s after the stop, how fast they came and what held them; the tank's way after the stop
import sqlite3,json,math,sys,collections as C
from sim import load,state,at
db=sys.argv[1]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
spells=C.Counter(); why=C.Counter(); tot=0
for k in load(db,{sys.argv[2]}):
    rt,inst,stood,op,T,U=k; st,=d.execute('select started_ms from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone()
    print('==',inst,f'stop {(stood-st)/1000:.1f}','tank',[(s,)+tuple(round(z) for z in at(T,stood+s*1000)) for s in(-2,0,2,4,6,8)])
    for u,(n,b,e,v) in U.items():
        if not b<=stood<e: continue
        g=[round(math.dist(at(v,stood+s*1000),at(T,stood+s*1000))) if at(v,stood+s*1000) else None for s in(0,2,4,6,8)]
        if g[2] is None or g[2]<=8: continue
        r=d.execute('select t,x/100.0,y/100.0,spell from creature_sample where instance_id=? and unit=? and t between ? and ? order by t',(inst,u,stood-4000,stood+6000)).fetchall()
        m=sum(math.dist(a[1:3],c[1:3])<.5 for a,c in zip(r,r[1:])); cs=C.Counter(x[3] for x in r if x[3]); go=[math.dist(a[1:3],c[1:3])/((c[0]-a[0])/1000) for a,c in zip(r,r[1:]) if math.dist(a[1:3],c[1:3])>=.5 and c[0]>a[0]]
        print(f'   {n[:16]:16s} yd at 0 2 4 6 8 s {g} joined {(b-stood)/1000:.1f} s, stood {m}/{len(r)-1} samples of 10 s, speed {sorted(go)[len(go)//2] if go else 0:.1f}, casts {dict(cs)}'); tot+=1; why[n[:16]]+=1
print(tot,why.most_common())
