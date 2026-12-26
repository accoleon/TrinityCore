# trio.py DB RUN : for each key when the off-route Terra Rumblers 12195053-55 engaged, on whom, the party's first strikes on them and where the tank stood
import sys,sqlite3,json,math
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); rn=int(sys.argv[2])
for kr,i,route,st in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
    M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(kr,)))
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' order by t",(rn,i)).fetchall():
        j=json.loads(p)
        if j['spawn_id'] not in (12195053,12195054,12195055,12195066,12195067,12195068): continue
        u=d.execute('select id from unit where guid=?',(j['guid'],)).fetchone()
        r=u and d.execute('select t,guid,spell,x/100.0,y/100.0 from damage_done where run_id=? and instance_id=? and target=? and t between ? and ? order by t limit 1',(rn,i,u[0],t-2000,t+6000)).fetchone()
        tk=[(g,s) for g,s in M.items() if s in(268,250,104)][0]
        q=d.execute('select x,y from member_sample where guid=? and t<=? order by t desc limit 1',(tk[0],t)).fetchone()
        print(i,route,round((t-st)/1000,1),j['name'],j['spawn_id'],'on',j['victim'],'first strike',r and ('%+.1f'%((r[0]-t)/1000),M.get(r[1]),r[2],'%.0f yd'%math.hypot(r[3]-j['x'],r[4]-j['y'])),'tank yd %.0f'%math.hypot(q[0]/100-j['x'],q[1]/100-j['y']),'tank at',(round(q[0]/100),round(q[1]/100)))
