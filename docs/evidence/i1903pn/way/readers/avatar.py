# the third gather of a key: when each of its creatures and the patrol 12195065 came into the fight, what woke it, where the tank fought, the deaths.  avatar.py DB
import sqlite3,sys,json
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True)
for k,run,i,st in d.execute("select id,run_id,instance_id,started_ms from keystone_run where route='log-23320902' order by instance_id").fetchall():
    f=lambda t:(t-st)/1000
    b=None
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='capacity' order by t",(run,i)):
        j=json.loads(p)
        if j.get('result')=='decide' and '22.0' in str(j.get('route_pulls')): b=(t,j); break
    if not b: print(f'key {i}: no third gather'); continue
    t0=b[0]; print(f"\nkey {i}: third gather begun {f(t0):.0f} pulls {b[1].get('route_pulls')} beside {b[1].get('beside')} proj {b[1].get('candidates')}")
    for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='pull' and t between ? and ? and type in('engaged','chain','stand') order by t",(run,i,t0,t0+150000)):
        j=json.loads(p); r=j.get('result')
        if ty=='engaged' and j.get('entry')==241869: print(f"  {f(t):7.1f} ENGAGED Avatar of Determination spawn {j['spawn_id']} "+str({x:j.get(x) for x in('by','victim','target','yd','reason','x','y') if x in j}))
        if ty=='chain' and r in('stand_plan','stand_patrol','stand_moved','stand_beside','meets','meets_none','collapsed','gathered','pause','stand_patrol_none') or ty=='stand' and r.startswith('patrol'):
            print(f"  {f(t):7.1f} {ty}.{r} "+' '.join(f'{x}={round(v,1) if isinstance(v,float) else v}' for x,v in j.items() if x not in('group','instance_id','result','chain','kind','name','entry'))[:210])
    q=d.execute("select name,begin_ms,end_ms,begin_x,begin_y,reason,end_hp from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=241869 and begin_ms between ? and ? order by begin_ms",(run,i,t0-20000,t0+200000)).fetchall()
    for n,x,e,bx,by,rs,hp in q: print(f"  combat {n} {f(x):.1f}-{f(e) if e else 0:.1f} at {bx},{by} {rs} left {hp}")
