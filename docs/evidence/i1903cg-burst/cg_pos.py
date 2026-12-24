import sqlite3,json,sys,math
db,name,a,b=sys.argv[1:5]; c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); a=float(a);b=float(b)
nm=dict(c.execute("select guid,name from bot")); g=[k for k,v in nm.items() if v==name][0]
inst=c.execute("select instance_id from member_sample where run_id=(select max(run_id) from keystone_run) and guid=? limit 1",(g,)).fetchone()[0]; s0=c.execute("select started_ms from keystone_run where run_id=(select max(run_id) from keystone_run) and instance_id=?",(inst,)).fetchone()[0]
tk=[k for k,v in nm.items() if v=="Kedrel"+name[-2:]][0]
ev=[]
T={t//1000:(x,y) for t,x,y in c.execute("select t,x/100.0,y/100.0 from member_sample where run_id=(select max(run_id) from keystone_run) and guid=? and t between ? and ?",(tk,s0+a*1000,s0+b*1000))}
for t,x,y,mv in c.execute("select t,x/100.0,y/100.0,flags from member_sample where run_id=(select max(run_id) from keystone_run) and guid=? and t between ? and ?",(g,s0+a*1000,s0+b*1000)):
    p=T.get(t//1000); ev.append((t,0,f"POS {x:.0f},{y:.0f} tank {p and '%.0f,%.0f'%p} {p and round(math.dist(p,(x,y)))}yd"))
for t,f,ty,p in c.execute("select t,feature,type,payload from event where run_id=(select max(run_id) from keystone_run) and guid=? and t between ? and ?",(g,s0+a*1000,s0+b*1000)):
    d=json.loads(p)
    if ty in ("round","leg","corridor","claim","release","order","hold") or f in("way","gate","pace"):
        k={x:(round(v,0) if isinstance(v,float) else v) for x,v in d.items() if x in("caller","result","walk","owner","why","kind","step","state","reason","dst_x","dst_y","entry","creature_yd","goal_x","goal_y","way_x","way_y","spot_x","spot_y","use_entry","yd","case","seconds","until_ms","at_yd")}
        ev.append((t,1,f"   {f}.{ty} "+" ".join(f"{x}={v}" for x,v in k.items())))
last=None
for t,_,s in sorted(ev):
    if s==last: continue
    last=s; print(f"{(t-s0)/1000:.1f} {s}")
