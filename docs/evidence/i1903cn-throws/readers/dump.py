import sqlite3,sys,json
db,kid,name,sec,pre,post=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]),float(sys.argv[5]),float(sys.argv[6])
q=sqlite3.connect(f"file:/tmp/i1903cn/{db}.sqlite?mode=ro",uri=True)
i,s=q.execute("select instance_id,started_ms from keystone_run where run_id=4 and id=?",(kid,)).fetchone()
mem=dict(q.execute("select guid,substr(name,1,4) from keystone_member where keystone_run=?",(kid,)))
g=[a for a,b in mem.items() if b==name][0]; t0=s+sec*1000; a,b=t0-pre*1000,t0+post*1000
units=dict(q.execute("select id,name from unit")); R=[]
for t,sp,d,ab,h,mh,k,m in q.execute("select t,spell,damage,absorbed,hp,max_hp,killed,guid from damage_taken where run_id=4 and instance_id=? and t between ? and ? and damage+absorbed>0.02*max_hp",(i,a,b)):
    R.append((t,f"HIT {mem.get(m)} {sp} {100*(d+ab)/mh:.0f}% (abs {100*ab/mh:.0f}) hp {100*(h or 0)/mh:.0f} {'KILLED' if k else ''}"))
for t,c,sp,e,mh,tg in q.execute("select t,guid,spell,effective,target_max_hp,target from heal_done where run_id=4 and instance_id=? and t between ? and ? and effective>0.03*target_max_hp",(i,a,b)): R.append((t,f"   heal {mem.get(c)} {sp} -> {units.get(tg)} {100*e/mh:.0f}%"))
for t,c,m,n,p,l,r in q.execute("select t,guid,member,now_pct,projected_pct,loss_pct,random_hit_pct from heal_projection where run_id=4 and instance_id=? and t between ? and ?",(i,a,b)): R.append((t,f"      proj {units.get(m,m)[:4]} now {n/1000:.0f} proj {p/1000:.0f} loss {l/1000:.0f} rnd {r/1000:.0f}"))
for t,m,sp,w,dur in q.execute("select t,guid,spell,what,duration_ms from member_aura where run_id=4 and guid=? and t between ? and ?",(g,a,b)): R.append((t,f"        aura {mem[m]} {sp} what {w} {dur}"))
for t,c,f,ty,p in q.execute("select t,guid,feature,type,payload from event_row where run_id=4 and instance_id=? and t between ? and ?",(i,a,b)): 
    if len(sys.argv)>7 and not any(x in f+'.'+ty for x in sys.argv[7].split(',')): continue
    R.append((t,f"  [{mem.get(c)}] {f}.{ty} {p[:330]}"))
for t,x in sorted(R,key=lambda z:z[0]): print(f"{(t-t0)/1000:6.2f} {x}")
