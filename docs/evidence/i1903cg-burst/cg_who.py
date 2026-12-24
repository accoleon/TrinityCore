import sqlite3,json,sys,collections,math
db=sys.argv[1]; c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
nm=dict(c.execute("select guid,name from bot")); H={r[0]:r for r in c.execute("select instance_id,started_ms from keystone_run where run_id=(select max(run_id) from keystone_run)")}
for name,a,b in [x.split(":") for x in sys.argv[2:]]:
    g=[k for k,v in nm.items() if v==name][0]; a,b=float(a),float(b)
    inst=c.execute("select instance_id from member_sample where run_id=(select max(run_id) from keystone_run) and guid=? limit 1",(g,)).fetchone()[0]; s0=H[inst][1]
    print("==",name); last=None; n=0
    for t,f,ty,p in c.execute("select t,feature,type,payload from event where run_id=(select max(run_id) from keystone_run) and guid=? and t between ? and ? order by t",(g,s0+a*1000,s0+b*1000)):
        d=json.loads(p); key=None
        if ty=="leg": key=("leg",d.get("caller"))
        elif ty in("claim","release") and "owner" in d: key=(ty,d["owner"],d.get("why"))
        elif ty=="order": key=("order",d.get("kind"),d.get("state"),d.get("reason"),d.get("step"),d.get("target_entry"))
        elif f in("boon","gate","gates","dungeon_boon"): key=(f,ty,json.dumps({k:d[k] for k in d if k in("result","reason","at","yd","errand","entry","use_entry","walk_yd","detour_yd","why")}))
        if key and key!=last:
            print(f"  {(t-s0)/1000:.1f}",*[str(k) for k in key]); last=key
