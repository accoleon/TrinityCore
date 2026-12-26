import sqlite3,json,sys
db,lab,lo,hi,feats=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]),sys.argv[5].split(',')
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for i,run,inst,st in c.execute("select id,run_id,instance_id,started_ms from keystone_run order by instance_id").fetchall():
    mem=dict(c.execute("select guid,name from keystone_member where keystone_run=?",(i,)))
    spec=dict(c.execute("select guid,spec from keystone_member where keystone_run=?",(i,)))
    N={104:'BEAR',264:'SHAM',261:'ROGU',62:'MAGE',71:'WARR',268:'BREW',250:'BLOD'}
    if list(mem.values())[0][-2:]!=lab: continue
    q=f"select t,guid,feature,type,payload,x,y from event_row where run_id=? and t between ? and ? and guid in ({','.join(map(str,mem))}) and feature in ({','.join('?'*len(feats))}) order by t"
    for t,g,f,ty,p,x,y in c.execute(q,(run,st+lo*1000,st+hi*1000,*feats)):
        p=json.loads(p); r=p.pop('result','')
        for k in('group','instance_id','key_level','tank_hp_pct'):p.pop(k,None)
        s=' '.join(f"{k}={round(v,1) if isinstance(v,float) else v}" for k,v in p.items())
        print(f"{(t-st)/1000:6.1f} {N.get(spec[g],spec[g])} ({x or 0:.0f},{y or 0:.0f}) {f}.{ty}.{r} {s[:int(sys.argv[6])]}")
