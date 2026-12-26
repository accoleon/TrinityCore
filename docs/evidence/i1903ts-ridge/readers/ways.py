"""ways.py DB [LABELS]: from the snow field's stand to the ridge: every way the tank planned (pull/approach), chain target/skip, patrol waits and the pack it named."""
import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(R,)).fetchall():
    lab=c.execute('select name from keystone_member where keystone_run=? limit 1',(k,)).fetchone()[0][-2:]
    if len(sys.argv)>2 and lab not in sys.argv[2:]: continue
    print('==',lab);o=[]
    for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='pull' and type in('approach','chain','patrol_pass','engaged','patrol_wait') and t>=? order by t",(R,i,s+100000)):
        d=json.loads(p);q=(t-s)/1000
        if ty=='approach' and d.get('head_spawn',0)>=12195060: o.append((q,f"way {d['result']}/{d['when']} head {d['head_spawn']} from ({d['from_x']:.0f},{d['from_y']:.0f}) by {d.get('on_way_spawn')} r {d.get('on_way_radius',0):.0f} line {d.get('on_way_line_yd')}"))
        if ty=='chain' and d.get('chain')==1250 and d['result'] in('skip','target','begin','start','walk','joined'): o.append((q,f"  chain {d['result']} {d.get('why','')} {d.get('spawn_id','')} yd {d.get('distance',0):.0f} wp {d.get('waypoints_n')} hold {d.get('hold')}"))
        if ty=='patrol_pass': o.append((q,f"  patrol {d['result']} {d.get('walk')} wait {d.get('wait_s')} {d.get('patrols')}"))
        if ty=='engaged' and d.get('spawn_id',0)>=12195060: o.append((q,f"  ENGAGED {d['spawn_id']} {d['name']}"))
    e=0
    for q,x in o:
        print(round(q,1),x)
        if 'ENGAGED 1219507' in x or 'ENGAGED 1219508' in x: e+=1
        if e>2: break
