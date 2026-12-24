import sqlite3,sys,json
db,run,name,a,b=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]),float(sys.argv[5])
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); q=lambda s,*x:c.execute(s,x).fetchall()
g=q("select guid from bot where name=?",name)[0][0]; inst=q("select instance_id from member_sample where run_id=? and guid=? limit 1",run,g)[0][0]
s0=q("select started_ms from keystone_run where run_id=? and instance_id=?",run,inst)[0][0]
N=json.load(open("/home/accoleon/wowmidnight-runtime/cache/telemetry/spell-names.json")); 
o=[]
for t,p in q("select t,payload from event where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ? order by t",run,g,s0+a*1000,s0+b*1000):
    d=json.loads(p); s=str(d["spell"]); n=N.get(s,s); n=n if isinstance(n,str) else str(n); o.append(f"{(t-s0)/1000:.1f} {n[:18]}>{(d.get('target') or '')[:9]}")
print(name,"; ".join(o))
