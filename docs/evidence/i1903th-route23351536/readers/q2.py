import sqlite3,json,sys
db,lab,lo,hi=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for i,run,inst,st in c.execute("select id,run_id,instance_id,started_ms from keystone_run order by instance_id").fetchall():
    mem=dict(c.execute("select guid,name from keystone_member where keystone_run=?",(i,)))
    if list(mem.values())[0][-2:]!=lab: continue
    skip={'stand_reason','route_skip','stand_pack','patrol_backs','open_refused','move_refused','melee_gate','stats'}
    q=f"select t,guid,feature,type,payload,x,y from event_row where run_id=? and t between ? and ? and guid in ({','.join(map(str,mem))}) and feature='pull' order by t"
    for t,g,f,ty,p,x,y in c.execute(q,(run,st+lo*1000,st+hi*1000)):
        if ty in skip: continue
        p=json.loads(p); r=p.pop('result','')
        if ty=='stand' or (ty=='approach') or r in('not_asked',): continue
        s=' '.join(f"{k}={round(v,1) if isinstance(v,float) else v}" for k,v in p.items())
        print(f"{(t-st)/1000:6.1f} {mem[g][:6]} ({x or 0:.0f},{y or 0:.0f}) {ty}.{r} {s[:int(sys.argv[5]) if len(sys.argv)>5 else 330]}")
