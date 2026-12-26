"""ctx.py ARCHIVE LETTERS SECOND BEFORE AFTER: orders, casts, target rows of the party round a second; the boss's target and every member's place to it."""
import sys, sqlite3, json, math
a,lab,z,bf,af=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
c=sqlite3.connect(f'file:{a}?mode=ro',uri=True)
m=dict((g,n) for g,n in c.execute("select guid,name from keystone_member where name like ?",('%'+lab,)))
st,inst=c.execute("select started_ms,instance_id from keystone_run k join keystone_member m on m.keystone_run=k.id where m.name like ?",('%'+lab,)).fetchone()
lo,hi=st+(z-bf)*1000,st+(z+af)*1000; gs=','.join(map(str,m)); R=[]
skip={'metrics','heal','loot','perf','z','facing'}
for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where guid in ({gs}) and t between ? and ?",(lo,hi)):
    if f in skip or ty in ('cast_unverified','defensive_forecast','moving_cast'): continue
    d=json.loads(p); keep={k:v for k,v in d.items() if v not in ('',0,None,[],False) and k not in ('party','order_id','bot','site','map','cast_distance','read_distance','deferrals','read_ms','spot_x','spot_y','spot_z','power_before','runes_before','hp_from','hp_to')}
    R.append((t,f"{m[g][:7]} {f}.{ty} {json.dumps(keep)[:230]}"))
u={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
for t,g,sp,ta,am in c.execute(f"select t,guid,spell,target,amount from damage_done where guid in ({gs}) and t between ? and ?",(lo,hi)):
    if u[ta][0] in (244100,246404,241812): R.append((t,f"{m[g][:7]} BLOW on {u[ta][1]} spell {sp} {am}"))
for t,s,g,sp,hr,ab,o in c.execute(f"select t,source,guid,spell,health_removed,absorbed,outcome from damage_taken where guid in ({gs}) and t between ? and ?",(lo,hi)):
    if s and u[s][0] in (244100,246404,241812): R.append((t,f"   BOSS {u[s][1]} {sp} on {m[g][:7]} {o} {hr} abs {ab}"))
b=[i for i,(e,_) in u.items() if e in (244100,246404,241812)]
for t,un,x,y,hp,ta in c.execute(f"select t,unit,x,y,hp,target from creature_sample where instance_id=? and unit in ({','.join(map(str,b))}) and t between ? and ?",(inst,lo,hi)):
    if len(sys.argv)>6 and u[un][0]!=int(sys.argv[6]): continue
    q=[]
    for g in m:
        s=c.execute("select x,y,hp,max_hp from member_sample where guid=? and t<=? order by t desc limit 1",(g,t)).fetchone(); q.append(f"{m[g][:4]} {math.dist((x,y),s[:2])/100:.0f}yd {100*s[2]//max(1,s[3])}%")
    R.append((t,f"      BOSS at {x/100:.0f},{y/100:.0f} hp {hp} target {u.get(ta,(0,ta))[1]} | "+' '.join(q)))
for t,s in sorted(R): print(f"{(t-st)/1000-z:+6.1f} {s}")
