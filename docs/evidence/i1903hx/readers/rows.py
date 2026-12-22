import sqlite3,json,sys
db,run,sfx=sys.argv[1],int(sys.argv[2]),sys.argv[3]; lim=float(sys.argv[4])
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
g={a:n for a,n in c.execute("select guid,name from bot") if n.endswith(sfx)}
R=[(t,a,f"{f}.{y}",x,z,json.loads(p)) for t,a,f,y,x,z,p in c.execute("select t,guid,feature,type,x,y,payload from event where run_id=? and map=2825 and feature in ('pull','way','run','spot') order by t,id",(run,)) if a in g]
t0=next(r[0] for r in R if r[2]=="run.keystone" and r[5].get("result")=="running")
drop={"group","instance","pull_n","chain","legs","group_guid","instance_id","run_id"}
last=None
for t,a,k,x,y,d in R:
    s=(t-t0)/1000
    if s<-1 or s>lim: continue
    if k in ("pull.engaged",): d={q:d.get(q) for q in ("spawn_id","name","nearest_yd","in_pack")}
    elif k not in("pull.chain","pull.approach","pull.walk_plan","way.round","pull.way","pull.route"): continue
    sig=(k,a,d.get("result"),d.get("spawn_id"),d.get("head_spawn"))
    if sig==last and k in("pull.chain",): continue
    last=sig
    print(f"{s:6.1f} {g[a][:-2][:7]:7} ({x or 0:.0f},{y or 0:.0f}) {k} "+" ".join(f"{q}={round(v,1) if isinstance(v,float) else v}" for q,v in d.items() if q not in drop and v not in("",None)))
