import sqlite3,sys,json
s,k,sp=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
i=c.execute('select instance_id from keystone_run where id=?',(k,)).fetchone()[0]
for (p,) in c.execute("select payload from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged'",(run,i)):
    j=json.loads(p)
    if j['spawn_id']==sp: print(int(j['guid'].split('-')[-1],16)); break
