import sqlite3,json,sys
# gather 2: stand and kills. stand = first Spirit of 11000625 combat begin; log 115->175
S=json.loads(sys.argv[1]) if len(sys.argv)>1 else None
for db,k in (('oj',10),('on',13),('ov',11),('ox',11),('oy',11),('pd',4),('pd',6),('pd',9),('pd',10)):
    d=sqlite3.connect(f'file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/{db}.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
    g=d.execute("select payload,t from event_row where run_id=? and instance_id=? and feature='pull' and type='walk_plan' and payload like '%gathered%' and t between ? and ? order by t limit 1",(rn,i,st+95000,st+140000)).fetchone()
    x=d.execute("select u.name,(begin_ms-?)/1000,(end_ms-?)/1000,end_by from creature_combat c join unit u on u.id=c.unit where c.run_id=? and instance_id=? and begin_ms between ? and ? and u.entry in(241816,245855,241813,241814,241809,241808) order by end_ms",(st,st,rn,i,st+80000,st+145000)).fetchall()
    f=min(q[1] for q in x); 
    print(db,k,'first',f,'gathered',g and round((g[1]-st)/1000),'kills',[(q[0].split()[0][:5],q[2]) for q in x if q[3]=='killed'],'n',len(x))
