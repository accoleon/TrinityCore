import sqlite3,json,sys
db=sys.argv[1]; back=float(sys.argv[2]); only=[int(x) for x in sys.argv[3].split(',')] if len(sys.argv)>3 else None
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); R=c.execute("select max(run_id) from keystone_run").fetchone()[0]
for inst,st in c.execute("select instance_id,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall():
    if only and inst not in only: continue
    b=c.execute("select min(begin_ms) from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and u.entry=241812",(R,inst)).fetchone()[0]
    if not b: print('inst',inst,'none'); continue
    print('inst',inst,(b-st)/1000)
    for t,f,ty,p in c.execute("select t,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and (type in('leftover') or type='chain' or (feature='gate' and type='done') or (type='carry')) order by t",(R,inst,b-back*1000,b+1500)):
        d=json.loads(p)
        if d.get('result') in('member_wait','follow_free','stand_area','stand_clear','member_to_puller'): continue
        print('  %6.1f %s'%((t-b)/1000,ty),{k:(round(v,2) if isinstance(v,float) else v) for k,v in d.items() if k in('result','why','creatures','beside_yd','chance','fighting','near','held_by','stand_ms','seconds','entry','value','off_tank','health_pct','wakes_ms','wake_walk_yd','tank_chance')})
