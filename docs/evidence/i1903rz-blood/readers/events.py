import sqlite3,json,sys
db,lab,lo,hi=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]);F=sys.argv[5].split(',') if len(sys.argv)>5 else None
c=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True)
r=c.execute("select max(run_id) from keystone_run").fetchone()[0]
for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(r,)).fetchall():
    M=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(kid,)))
    if not any(n.endswith(lab) for n in M.values()): continue
    for t,g,f,ty,p in c.execute('select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? order by t',(r,ins,s+lo*1000,s+hi*1000)):
        if F and f not in F: continue
        print(round((t-s)/1000,2),M.get(g,g),f,ty,p[:420])
