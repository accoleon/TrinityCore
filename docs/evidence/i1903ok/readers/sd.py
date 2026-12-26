import sqlite3,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
    g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
    h={}
    for t,u in d.execute('select t,target from damage_done where guid=? and spell=196733 and t between ? and ?',(g,st,st+60000)): h.setdefault(round((t-st)/1000),set()).add(u)
    print(inst,{k:len(v) for k,v in h.items()})
