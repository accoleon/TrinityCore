import sqlite3
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1914e/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
r=c.execute("select max(run_id) from run").fetchone()[0]; print('run',c.execute("select * from run where run_id=?",(r,)).fetchone())
n=dict(c.execute("select guid,name from bot"))
print('-- quest events by bot')
for x in c.execute("select guid,subsystem||'.'||feature||'.'||type e,count(*),min(payload) from event_row where run_id=? and (subsystem='Quest' or type in('accepted','accept','turned_in','reward') or feature='quest') group by 1,2 order by 3 desc limit 25",(r,)): print(n.get(x[0]),x[1],x[2],x[3][:140])
print('-- damage done by map'); 
for x in c.execute("select d.guid,d.map,d.instance_id,count(*),sum(amount) from damage_done d where run_id=? group by 1,2,3 order by 5 desc limit 12",(r,)): print(n.get(x[0]),*x[1:])
print('-- encounters'); print(c.execute("select encounter_id,name,difficulty,group_size,opened_ms,ended_ms from encounter where run_id=?",(r,)).fetchall())
