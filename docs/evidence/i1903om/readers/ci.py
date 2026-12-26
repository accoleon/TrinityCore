import sqlite3,json
d=sqlite3.connect('file:om.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
for inst,st,g in d.execute("select k.instance_id,k.started_ms,m.guid from keystone_run k join keystone_member m on m.keystone_run=k.id where k.run_id=? and route='log-24460440' and m.spec=268",(run,)).fetchall():
    print(inst,[(round((t-st)/1000,1),json.loads(p).get('line')) for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and payload like '%guard_plan%' and payload like '%1241059%' and t between ? and ?",(run,g,st+30000,st+130000))])
