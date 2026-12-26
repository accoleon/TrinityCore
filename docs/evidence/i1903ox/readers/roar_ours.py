import sqlite3,json,sys
c=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/os.sqlite?mode=ro',uri=True)
K={i:(s,p[-3:],r) for i,s,p,r in c.execute("select instance_id,started_ms,party,route from keystone_run where run_id=2")}
import collections
ev=collections.defaultdict(list); o=collections.Counter()
for t,i,p in c.execute("select t,instance_id,payload from event_row where run_id=2 and feature='rotation' and type='interrupt_outcome' and payload like '%1309919%'"):
    d=json.loads(p); o[d.get('result')]+=1
print('outcomes',o)
for f,ty,p in c.execute("select feature,type,payload from event_row where run_id=2 and payload like '%1309919%' group by feature,type limit 30"): print(f,ty,p[:300])
