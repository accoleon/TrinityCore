import sqlite3,sys,json,math
db=sqlite3.connect(sys.argv[1])
for inst,run,route,st in db.execute("select instance_id,run_id,route,started_ms from keystone_run order by route").fetchall():
    ev=[((t-st)/1000,json.loads(p)) for t,p in db.execute("select t,payload from event_row where instance_id=? and run_id=? and type='chain' and t>? order by t",(inst,run,st+100000))]
    fd=next((e[0] for e in ev if e[1].get('result')=='draw'),None)
    if fd is None: print(route,'-'); continue
    rg=next((e[0] for e in ev if e[1].get('result')=='regroup' and e[0]>fd),None)
    sp=[e for e in ev if e[1].get('result')=='stand_plan' and e[0]<fd][-1][1]; x,y=sp['fight_x'],sp['fight_y']
    arr={}
    for t,n,px,py in db.execute("select s.t,b.name,s.x,s.y from member_sample s join bot b on b.guid=s.guid where s.instance_id=? and s.run_id=? and s.t between ? and ? order by s.t",(inst,run,st+fd*1000,st+330000)):
        if n not in arr and math.hypot(px/100-x,py/100-y)<=25 : arr[n]=round((t-st)/1000)
    print('%-13s draw %.0f regroup %s kind %s stand (%.0f,%.0f) within 25 yd: %s'%(route,fd,rg and round(rg),sp['kind'],x,y,arr))
