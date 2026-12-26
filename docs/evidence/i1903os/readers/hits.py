import sqlite3,sys
db,run,suf,a,b,sp=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]),float(sys.argv[5]),int(sys.argv[6])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    M={g:(n,x) for g,n,x in c.execute("select guid,name,spec from keystone_member where keystone_run=?",(k,))}
    if not any(n.endswith(suf) for n,_ in M.values()): continue
    g=next(g for g,(n,x) in M.items() if x==sp)
    for r in c.execute("select dt.t-?,u.name,dt.spell,dt.damage,dt.absorbed,dt.hp from damage_taken dt left join unit u on u.id=dt.source where run_id=? and dt.guid=? and dt.t between ? and ? order by dt.t",(s,run,g,s+a*1e3,s+b*1e3)): print(r)
