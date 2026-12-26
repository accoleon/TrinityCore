# Every creature left of the last fight as a gather or a boss began beside it: its health, the seconds foreseen, how long it lived in this fight, and
# the damage it took per 10 s in its own key (unit ids repeat between the instances of one wave). leftovers.py DB [ROUTE]
import sqlite3,sys,json
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); route=sys.argv[2] if len(sys.argv)>2 else None
last=d.execute("select max(run_id) from keystone_run").fetchone()[0]
for run,i,st,rt in d.execute("select run_id,instance_id,started_ms,route from keystone_run where run_id=? order by route,instance_id",(last,)).fetchall():
    if route and rt!=route: continue
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='leftover' and json_extract(payload,'$.result')='overlap' order by t",(run,i)).fetchall():
        j=json.loads(p); o=[]
        for u,n,e,by in d.execute("select u.id,u.name,c.end_ms,c.end_by from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.guid like 'Creature%' and begin_ms<?-1500 and (end_ms is null or end_ms>?) and u.name not in('Glacial Tomb')",(run,i,t,t)):
            q=[round((d.execute("select sum(amount) from damage_done where run_id=? and instance_id=? and target=? and t>=? and t<?",(run,i,u,t+a*1000,t+(a+10)*1000)).fetchone()[0] or 0)/1e6,1) for a in(-10,0,10,20,30)]
            h=d.execute("select hp from creature_sample where run_id=? and instance_id=? and unit=? and t between ?-3000 and ?+3000 order by abs(t-?) limit 1",(run,i,u,t,t,t)).fetchone()
            o.append(f"{n} {(h[0] if h and h[0] else 0)/1e6:.1f}M lives {'-' if not e else round((e-t)/1000)} s ({by}), damage in M from -10 s on {q}")
        print(f"{rt} key {i} {(t-st)/1000:6.0f} {'boss  ' if j.get('boss') else 'gather'} left {j.get('creatures')} health {j.get('health',0)/1e6:.1f}M death_s {round(j.get('death_s',-1),1)} end_s {round(j.get('end_s',-1),1)} fought_s {round(j.get('fought_s',-1),1)} arrive_s {round(j.get('arrive_s',-1),1)} proj_kill_s {round(j.get('proj_kill_s',-1),1)}: "+'; '.join(o))
