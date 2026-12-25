# each snow field gather's draw: legs by second since the chain's begin, pauses, the planned stand, the tank's place at the end; usage draws.py DB RUN [INST]
import sqlite3,json,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); only=int(sys.argv[3]) if len(sys.argv)>3 else 0
CH={12170,12220,11190,11240,10220,9180,9250,1160}
for i,r,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    if only and i!=only: continue
    b=None
    for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' order by t",(run,i)):
        j=json.loads(p); c=j.get('chain'); res=j['result']
        if c not in CH: continue
        if res=='begin':
            if b: print('   ',' '.join(o))
            b=t; o=[]; hold=0; print(f"{r} {i} chain {c} begins {(t-st)/1000:.0f} living {j['living']} at ({j['x']:.0f},{j['y']:.0f})"); continue
        if not b: continue
        s=(t-b)/1000
        if res=='stand_plan': o.append(f"[plan ({j['x']:.0f},{j['y']:.0f}) {j['stand_yd']:.0f}yd]")
        elif res=='draw': o.append(f"{s:.0f}:draw{j.get('leg')}")
        elif res=='pause': o.append(f"{s:.0f}:PAUSE({j.get('why')})")
        elif res=='pause_end': o.append(f"{s:.0f}:end({j.get('why')})")
        elif res in('stop','stand','collapsed','shelter','follow_held'): 
            o.append(f"{s:.0f}:{res}({j.get('why') or j.get('kind') or ''}{','+str(j.get('near'))+'/'+str(j.get('fighting')) if res=='collapsed' else ''}{' at (%.0f,%.0f)'%(j['x'],j['y']) if 'x' in j and res=='stand' else ''})")
        if res=='collapsed': print('   ',' '.join(o)); b=None
    if b: print('   ',' '.join(o))
