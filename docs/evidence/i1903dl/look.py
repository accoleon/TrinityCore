import sqlite3,sys,json
db=sqlite3.connect(sys.argv[1]); t0s=float(sys.argv[2]); t1s=float(sys.argv[3]); only=sys.argv[4].split(',') if len(sys.argv)>4 else None
for inst,run,route,st in db.execute("select instance_id,run_id,route,started_ms from keystone_run order by instance_id").fetchall():
    if only and str(inst) not in only: continue
    print("== inst",inst,route)
    for t,typ,feat,nm,pl in db.execute("select e.t,e.type,e.feature,b.name,e.payload from event_row e left join bot b on b.guid=e.guid where e.instance_id=? and e.run_id=? and e.t between ? and ? and ((e.subsystem='Group' and e.feature='pull') or e.feature='route' or (e.feature='way')) order by e.t",(inst,run,st+t0s*1000,st+t1s*1000)):
        p=json.loads(pl); [p.pop(k,None) for k in ('group','instance_id')]
        if typ in ('stand_pack',): continue
        print("%.1f"%((t-st)/1000),nm,feat,typ,' '.join('%s=%s'%(k,(round(v,1) if isinstance(v,float) else v)) for k,v in p.items())[:420])
