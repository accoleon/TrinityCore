"""poolwhy.py ARCHIVE KEY FROM TO: the carry, gate and engaged rows of a key between two of its seconds, and what struck each user of a pool"""
import sqlite3,sys,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]; key,a,b=sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
kid,inst,st=[r for r in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)) if c.execute('select name from keystone_member where keystone_run=? limit 1',(r[0],)).fetchone()[0].endswith(key)][0]
m=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(kid,))); q=','.join(map(str,m))
for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and guid in({q}) and t between ? and ? and (feature in('gate') or type in('carry','engaged','use_end','use_begin','gate_use','carry_hold') or type like '%carry%' or type like '%gate%') order by t",(run,st+a*1000,st+b*1000)):
    d=json.loads(p); print(round((t-st)/1000,1),m[g][:-2],f,ty,{k:v for k,v in d.items() if v not in('',None,0,False) and k not in('instance_id','map_id')})
