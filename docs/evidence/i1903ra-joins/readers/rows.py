import sqlite3,sys,json
s,k,a,b,like=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]),sys.argv[5]; c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
i,st=c.execute('select instance_id,started_ms from keystone_run where id=?',(k,)).fetchone(); M=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,)))
for t,g,f,ty,pl in c.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? order by t",(run,i,st+a*1000,st+b*1000)):
    if any(x in f+'.'+ty for x in like.split(',')):
        j=json.loads(pl); [j.pop(q,0) for q in ('group','instance_id')]; print(round((t-st)/1000,1),M.get(g),f+'.'+ty,json.dumps({x:round(v,1) if isinstance(v,float) else v for x,v in j.items()})[:420])
