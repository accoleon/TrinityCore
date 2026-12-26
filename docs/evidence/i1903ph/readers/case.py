# case.py DB RUN : the passage events, the route pulls, who woke what and the deaths of a run's keys
import sqlite3,json,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); rn=int(sys.argv[2]) if len(sys.argv)>2 else d.execute('select max(run_id) from keystone_run').fetchone()[0]
for i,st in d.execute('select instance_id,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
    print('run',rn,'instance',i)
    for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and instance_id=? and ((feature='passage' and type not in('member')) or (feature='pull' and type in('engaged','route_pull')) or (feature='death' and type='died')) order by t",(rn,i)):
        j=json.loads(p); [j.pop(k,None) for k in('group','instance_id','guid','entry')]; print(round((t-st)/1000,1),ty,json.dumps(j)[:230])
