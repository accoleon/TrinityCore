# every creature left of the last fight as a gather or a boss began beside it: the seconds it was projected to live, how long it lived, and its damage taken by then.
# leftovers.py DB [ROUTE]
import sqlite3,sys,json
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); route=sys.argv[2] if len(sys.argv)>2 else 'log-23320902'
for run,i,st in d.execute("select run_id,instance_id,started_ms from keystone_run where route=? order by instance_id",(route,)).fetchall():
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='leftover' and json_extract(payload,'$.result')='overlap' order by t",(run,i)).fetchall():
        j=json.loads(p); o=[]
        for u,n,e,h in d.execute("select u.id,u.name,c.end_ms,c.end_hp from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.guid like 'Creature%' and begin_ms<?-1500 and (end_ms is null or end_ms>?) and u.name not in('Glacial Tomb')",(run,i,t,t)):
            q=[round((d.execute("select sum(amount) from damage_done where run_id=? and target=? and t between ? and ?",(run,u,t+a*1000,t+(a+10)*1000)).fetchone()[0] or 0)/1e6,1) for a in(0,10,20,30)]
            o.append(f"{n} lives {'-' if not e else round((e-t)/1000)} s, damage in M per 10 s {q}")
        print(f"key {i} {(t-st)/1000:6.0f} {'boss  ' if j.get('boss') else 'gather'} left {j.get('creatures')} health {j.get('health',0)/1e6:.1f}M projected fought_s {round(j.get('fought_s',-1),1)} arrive_s {round(j.get('arrive_s',-1),1)} proj_kill_s {round(j.get('proj_kill_s',-1),1)}: "+'; '.join(o))
