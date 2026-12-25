import sqlite3,sys,json,math
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run,inst,a,z=int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
kid,st=d.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(run,inst)).fetchone()
M=dict(d.execute('select guid,name from keystone_member where keystone_run=?',(kid,)))
R=[]
for b,e,n in d.execute("select begin_ms,end_ms,unit from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=246591 and begin_ms between ? and ?",(run,inst,st+a*1000,st+z*1000)): R.append((b,'TOMB',n,'life',round(((e or b)-b)/1000,1)))
J=d.execute('select t,x/100.0,y/100.0 from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=241869 and t between ? and ?',(run,inst,st+a*1000,st+z*1000)).fetchall()
for g,n in M.items():
    for t,x,y,hp,mx in d.execute('select t,x/100.0,y/100.0,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ?',(run,g,st+a*1000,st+z*1000)):
        j=min(J,key=lambda q:abs(q[0]-t)) if J else None
        R.append((t,'at',n,round(x,1),round(y,1),'jailer yd',round(math.dist((x,y),j[1:]),1) if j else '-','hp',round(100*hp/max(mx,1))))
for t,g,ty,p in d.execute("select t,guid,type,payload from event_row where run_id=? and t between ? and ? and (instance_id=? or json_extract(payload,'$.instance_id')=?) and type in('order','hazard','enemy_cast_begin','enemy_cast_end','root_free','root_wave','posture','prison_pick','stop','jail_wait','chain')",(run,st+a*1000,st+z*1000,inst,inst)):
    j=json.loads(p)
    if ty=='order' and j['kind'] not in('place','kick','dispel','target','stand','shelter'): continue
    if ty=='order' and j['state'] in ('accepted',): continue
    if ty=='enemy_cast_begin' and j.get('spell') not in (1240280,1241463,1241464): continue
    if len(sys.argv)>6 and ty in('order','hazard','posture') and M.get(g)!=sys.argv[6]: continue
    k={x:j[x] for x in('kind','state','reason','need','what','why','chosen','own_why','spell','spell_id','source','late','path_yd','cast_left_ms','spot_x','spot_y','target','role','from','deadline_in_ms','result','name') if x in j}
    R.append((t,ty,M.get(g,g),{a:(round(b,1) if isinstance(b,float) else b) for a,b in k.items() if b not in('',0)}))
for r in sorted(R,key=lambda r:r[0]): print(round((r[0]-st)/1000,1),*r[1:])
