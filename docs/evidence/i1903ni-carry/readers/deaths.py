# the hits of the last 6 s before each death, and the gate errands held at ground. usage: deaths.py DB
import sqlite3,json,sys
d=sqlite3.connect(sys.argv[1]); r=d.execute("select max(run_id) from keystone_run").fetchone()[0]
for i,st,route in d.execute("select instance_id,started_ms,route from keystone_run where run_id=?",(r,)).fetchall():
    for t,g,n in d.execute("select t.t,t.guid,b.name from damage_taken t join bot b on b.guid=t.guid where t.run_id=? and t.instance_id=? and killed=1",(r,i)).fetchall():
        print(route,i,n,(t-st)/1000)
        for x in d.execute("select round((t.t-?)/1000.0,1),u.name,t.spell,t.kind,t.damage,t.absorbed,t.hp,t.max_hp from damage_taken t left join unit u on u.id=t.source where t.run_id=? and t.guid=? and t.t between ? and ?",(st,r,g,t-6000,t+10)): print('   ',x)
    hs=[(round((t-st)/1000,1),round((json.loads(p).get('held_ms') or 0)/1000,1),n) for t,p,n in d.execute("select e.t,e.payload,b.name from event_row e left join bot b on b.guid=e.guid where e.run_id=? and e.instance_id=? and payload like '%dungeon_gate_use%' and payload like '%walk_hold%'",(r,i))]
    if hs: print(route,i,'gate errand held at ground, rows',len(hs),hs[:14])
