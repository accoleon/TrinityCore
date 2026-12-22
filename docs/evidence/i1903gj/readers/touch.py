import sqlite3,json,sys
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); R=int(sys.argv[2])
names=dict(c.execute("select guid,name from bot"))
for s in sys.argv[3].split(','):
    m=[g for g,n in names.items() if n.endswith(s) and n[:4] in("Viad","Kuko","Tufl","Tret","Saed")]; q=",".join(map(str,m))
    e=c.execute(f"select max(opened_ms) from encounter where run_id=? and name like '%Sentinel%' and instance_id=(select json_extract(payload,'$.instance_id') from event where run_id=? and guid=? and feature='run' and type='keystone' order by t desc limit 1)",(R,R,m[0])).fetchone()[0] or c.execute(f"select t from event where run_id=? and guid in({q}) and feature='stage' order by t desc limit 1",(R,)).fetchone()[0]
    print('==',s)
    for t,g,p,x,y in c.execute(f"select t,guid,payload,x,y from event where run_id=? and guid in({q}) and t>=? and feature='damage' and type='taken' and payload like '%1235641%' order by t",(R,e)):
        d=json.loads(p); print(f" touch {(t-e)/1000:.1f} {names[g][:4]} ({x:.1f},{y:.1f}) {d.get('amount',0)/1000:.0f}k")
        for t2,f,ty,p2,x2,y2 in c.execute("select t,feature,type,payload,x,y from event where run_id=? and guid=? and t between ? and ? and (feature='avoid' or (feature='encounter' and type='move') or (feature='steer' and type!='leg')) order by t",(R,g,t-2500,t)):
            d2=json.loads(p2); print(f"      {(t2-t)/1000:.2f} {f}.{ty} ({x2:.1f},{y2:.1f})",{k:(round(v,1) if isinstance(v,float) else v) for k,v in d2.items() if k in('what','source','why','reason','hazard_x','hazard_y','hazard_yd','spot_x','spot_y','kind','dest_x','dest_y','spots','safe','moving','travel_yd','refused')})
