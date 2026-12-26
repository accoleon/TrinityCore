"""str.py DB: every straight way after the snow field (pull/approach blocked_straight): what was tried; and every tank that left a shelter for a creature that did not fight (shelter/hold 'fighting' out of combat)."""
import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(R,)).fetchall():
    lab=c.execute('select name from keystone_member where keystone_run=? limit 1',(k,)).fetchone()[0][-2:]
    M=dict(c.execute('select guid,spec from keystone_member where keystone_run=?',(k,)).fetchall())
    for t,g,f,ty,p in c.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and ((feature='pull' and type='approach') or (feature='shelter' and type='hold')) order by t",(R,i)):
        d=json.loads(p);q=(t-s)/1000
        if ty=='approach' and str(d.get('result')).startswith('blocked_') : print(lab,round(q,1),d['result'],d['when'],d['head_spawn'],f"from ({d['from_x']:.0f},{d['from_y']:.0f}) by {d.get('on_way_spawn')} |",d.get('tried','')[:int(sys.argv[2]) if len(sys.argv)>2 else 600])
        if ty=='hold' and d.get('why')=='fighting' and g in M:
            r=c.execute('select flags,x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(R,g,t)).fetchone()
            n=c.execute('select count(*) from creature_combat where run_id=? and instance_id=? and begin_ms<=? and (end_ms is null or end_ms>=?)',(R,i,t,t)).fetchone()[0]
            if not n: print(lab,round(q,1),'HOLD out of combat',M[g],'victim',d.get('victim'),f"nearest shelter {d.get('nearest_centre_yd',0):.0f} yd at ({r[1]//100},{r[2]//100})")
