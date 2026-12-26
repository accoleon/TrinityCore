import sqlite3,json,collections as C
S='/home/accoleon/wowmidnight/stacks/active/%s/logs/worldserver/bots-events.sqlite'
for sl,run in (('i1903ri',4),('i1903rj',4),('i1903rl',3),('i1903rm',4)):
    d=sqlite3.connect(f'file:{S%sl}?mode=ro',uri=True); now=d.execute('select max(t) from event_row where run_id=?',(run,)).fetchone()[0]
    r=C.defaultdict(list)
    for k,i,rt,lv,st in d.execute('select id,instance_id,route,level,started_ms from keystone_run where run_id=?',(run,)).fetchall():
        G=[x[0] for x in d.execute('select guid from keystone_member where keystone_run=?',(k,))]
        T=[(t-st)/1000 for t,g in d.execute("select t,guid from event_row where run_id=? and instance_id=? and feature='death' and type='died'",(run,i)) if g in G]
        r[rt,lv].append((round((now-st)/1000),sum(x<=145 for x in T),sum(x<=300 for x in T),sum(x<=620 for x in T)))
    for k,v in sorted(r.items()): print(sl,k,'(age, deaths to 145, 300, 620)',v)
