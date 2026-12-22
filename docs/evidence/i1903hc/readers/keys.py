import sqlite3,json,time
c=sqlite3.connect("file:/home/accoleon/wowmidnight/stacks/active/i1903hc/logs/worldserver/bots-events.sqlite?mode=ro",uri=True)
r=c.execute("select max(run_id) from event").fetchone()[0];n=dict(c.execute("select guid,name from bot"));last=c.execute("select max(t) from event where run_id=?",(r,)).fetchone()[0]
print('run',r)
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='capacity' and payload like '%decide%'",(r,)):
    d=json.loads(p);print('%.0f s ago'%((last-t)/1000),n.get(g),d['key_level'],'max',d['gather_max'],'chosen',d['chosen'],d['reason'],d['route_pulls'],d['candidates'],'patrols',d['patrols'],'kill %.0f'%d['proj_kill_s'])
