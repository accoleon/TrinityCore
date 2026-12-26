import sqlite3,sys,json
S,inst,a,b,guidpart=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]),sys.argv[5]
c=sqlite3.connect(f'/tmp/px/{S}/ev.sqlite')
kid,run,t0=c.execute('select id,run_id,started_ms from keystone_run where instance_id=? order by id desc',(inst,)).fetchone()
g=c.execute('select guid from keystone_member where keystone_run=? and (name like ? or spec=? or role=?)',(kid,guidpart+'%',guidpart,guidpart)).fetchone()[0]
skip=set((sys.argv[6] if len(sys.argv)>6 else 'aura,posture,leg,claim,release,assist,cast_verified,melee_side_facing,out_of_melee,hazard,perf').split(','))
rows=[]
for t,f,ty,p in c.execute("select t,feature,type,payload from event_row where guid=? and run_id=? and t between ? and ?",(g,run,t0+a*1e3,t0+b*1e3)):
    if ty in skip or f in skip: continue
    d=json.loads(p); d={k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k not in('group','instance_id','key_level')}
    rows.append((t,f"{f}.{ty} "+' '.join(f'{k}={v}' for k,v in d.items())[:420]))
for t,s,am,ab,hp,mh,k in c.execute('select t,spell,health_removed,absorbed,hp,max_hp,killed from damage_taken where guid=? and run_id=? and t between ? and ?',(g,run,t0+a*1e3,t0+b*1e3)):
    rows.append((t,f"  <<< dmg {s} {100*(am or 0)/mh:.0f}% +{100*(ab or 0)/mh:.0f}a hp {100*(hp or 0)/mh:.0f}{' KILLED' if k else ''}"))
for t,s,e,src in c.execute('select t,spell,effective*100.0/target_max_hp,b.name from heal_done h join unit u on u.id=h.target join bot b on b.guid=h.guid where u.low=? and h.run_id=? and t between ? and ? and u.guid like "Player%"',(g,run,t0+a*1e3,t0+b*1e3)):
    if e and e>=1: rows.append((t,f"  +++ heal {s} {e:.0f}% by {src}"))
for t,r in sorted(rows): print(f'{(t-t0)/1e3:8.2f} {r}')
