"""What became of the gathers of a route, by which pulls were taken: outcomes.py DB ROUTE -> per decision, deaths of members until the next decision's outcome"""
import sqlite3,sys,json
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
for run,i,st in d.execute('select run_id,instance_id,started_ms from keystone_run where route=?',(sys.argv[2],)).fetchall():
    D=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='capacity' and feature='pull' and payload like '%\"decide\"%' order by t",(run,i))]
    dead=[t for t, in d.execute("select t from damage_taken where run_id=? and instance_id=? and killed=1 order by t",(run,i))]
    end=d.execute("select max(t) from damage_done where run_id=? and instance_id=?",(run,i)).fetchone()[0] or st
    for k,(t,j) in enumerate(D):
        p=[int(x.split('.')[0]) for x in j['route_pulls'].split(',') if x]
        if not p or min(p)<17 or min(p)>34 or min(p) in(28,): continue
        z=D[k+1][0] if k+1<len(D) else end
        print(sys.argv[1].split('/')[-2][:8],run,i,f"{(t-st)/1000:.0f}",f"#{min(p)}-{max(p)} n{j['chosen']} beside {j['beside']} {j['reason']} chance {j['proj_death_chance']:.2f} kill {j['proj_kill_s']:.0f} until next {(z-t)/1000:.0f}s deaths {[round((x-t)/1000) for x in dead if t<=x<z]}")
