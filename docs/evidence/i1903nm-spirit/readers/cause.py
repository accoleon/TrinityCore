import sqlite3,json
KEYS=[('w2.db',0,10,20.3,593),('w2.db',0,20,22.4,593),('w2.db',0,12,102,593),('w2.db',0,22,97.6,593),('w2.db',0,13,26.4,593),('w2.db',0,23,22.7,593),('w3.db',0,30,150.2,565),('w3.db',0,37,263.3,593),('w3.db',0,28,108.4,593),('w3.db',0,33,430.6,593),('w3.db',0,38,149.3,593),('i1903nd.db',3,11,334,593),('i1903nd.db',3,9,516,593),('i1903nd.db',3,7,380,565),('i1903nd.db',3,8,494,565),('i1903nd.db',3,8,199,565)]
S={593:(4248.9,-5165.7),565:None}
for f,run,i,at,sp in KEYS:
    d=sqlite3.connect(f); run=run or d.execute("select max(run_id) from keystone_run").fetchone()[0]
    st,rt=d.execute("select started_ms,route from keystone_run where run_id=? and instance_id=?",(run,i)).fetchone(); T=st+at*1000
    print('##',f,rt,i,at,sp)
    for t,n,x,y,p in d.execute("select t,b.name,x,y,payload from event_row e left join bot b on b.guid=e.guid where run_id=? and instance_id=? and feature='pull' and type='engaged' and t between ? and ? order by t",(run,i,T-1500,T+1500)):
        j=json.loads(p); print('  engaged',round((t-st)/1000,1),j['entry'],j['spawn_id']%1000,'victim',j['victim'],'pack' if j['in_pack'] else '','at',round(j['x']),round(j['y']))
        if j['spawn_id']%1000==sp: E=(j['x'],j['y'])
    for fe,ty in(('gate','pick'),('pull','patrol_pass'),('pull','stand_reason'),('pull','chain'),('pull','pull')):
        r=d.execute("select t,b.name,payload from event_row e left join bot b on b.guid=e.guid where run_id=? and instance_id=? and feature=? and type=? and t<=? order by t desc limit 1",(run,i,fe,ty,T+300)).fetchone()
        if r:
            j=json.loads(r[2]); print('  last',fe,ty,round((r[0]-st)/1000,1),{k:j[k] for k in('result','spawn','cost','nearest_spawn','walk','wait_s','reason','picker','entry','pack','candidates','costs','to_yd','tried','patrol_clear_yd') if k in j})
    o=[]
    for n,t,x,y in d.execute("select b.name,max(m.t),m.x,m.y from member_sample m join bot b on b.guid=m.guid where run_id=? and instance_id=? and t<=? group by m.guid",(run,i,T+300)): o.append((round(((x/100-E[0])**2+(y/100-E[1])**2)**.5,1),n))
    print('  yd to it',sorted(o))
    g=d.execute("select payload from event_row where run_id=? and instance_id=? and feature='gate' and type='errand' and t<=? order by t desc limit 6",(run,i,T+300)).fetchall()
    print('  errands',[(json.loads(p[0])['spawn']%1000,json.loads(p[0]).get('gathers_left')) for p in g])
