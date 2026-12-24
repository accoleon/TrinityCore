import sqlite3,sys,json,math,collections
db,run,name,a,b=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]),float(sys.argv[5]); skip=set((sys.argv[6] if len(sys.argv)>6 else "").split(","))
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); q=lambda s,*x:c.execute(s,x).fetchall()
g=q("select guid from bot where name=?",name)[0][0]
inst=q("select instance_id from member_sample where run_id=? and guid=? limit 1",run,g)[0][0]
s0=q("select started_ms from keystone_run where run_id=? and instance_id=?",run,inst)[0][0]
nm=dict(q("select guid,name from bot")); tank=[x for x,in q("select distinct guid from member_sample where run_id=? and instance_id=?",run,inst) if nm[x].startswith("Kedrel")][0]
T={int((t-s0)/1000):(x,y) for t,x,y in q("select t,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ?",run,tank,s0+a*1000-3000,s0+b*1000+3000)}
R=[]; last=None
for t,x,y,hp,mh,sp,fl,tg in q("select t,x/100.0,y/100.0,hp,max_hp,spell,flags,target from member_sample where run_id=? and guid=? and t between ? and ? order by t",run,g,s0+a*1000,s0+b*1000):
    k=int((t-s0)/1000)
    if last==k: continue
    last=k; d=T.get(k); R.append((t,f"POS {x:.0f},{y:.0f} tank {math.dist((x,y),d):.0f}yd tank@{d[0]:.0f},{d[1]:.0f} hp {hp*100//max(mh,1)} cast {sp} fl {fl} tgt {tg}" if d else "POS ?"))
D=("damage","heal","metrics")
for t,s,f,ty,p in q("select t,subsystem,feature,type,payload from event where run_id=? and guid=? and t between ? and ?",run,g,s0+a*1000,s0+b*1000):
    if f in D or f"{f}.{ty}" in skip or f in skip: continue
    R.append((t,f"   {f}.{ty} {p[:230]}"))
for t,x in sorted(R,key=lambda r:r[0]): print(f"{(t-s0)/1000:.1f} {x}")
