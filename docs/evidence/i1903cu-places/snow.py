# the snow gather: from the first strike of Cryo Surge, Pulverize, Glacial Tomb or Rumbling Ward for 120 s. usage: snow.py label=db:run ...
import sqlite3,sys,collections,math,json,statistics as st
S={1239871:'Cryo Surge',1240280:'Pulverize',1241464:'Glacial Tomb',1296519:'Rumbling Ward'}
SP={71:'Arms',262:'Ele',261:'Sub',250:'Blood',65:'Holy'}; Q=','.join(map(str,S)); med=lambda v: round(st.median(v),1) if v else None
for a in sys.argv[1:]:
  lab,db=a.split('='); db,run=db.split(':'); run=int(run)
  c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); H=collections.Counter(); al=0; deaths=0; wipes=0; M=collections.Counter(); walk=[0,0]; dmg=collections.Counter(); secs=0; tank=[]; heal=[]; per=[]; firstdeath=[]; big=collections.Counter()
  for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    mem={g:(SP.get(sp,sp),r) for g,sp,r in c.execute('select guid,spec,role from keystone_member where keystone_run=?',(kid,))}
    b=c.execute(f'select min(t) from damage_taken where run_id=? and instance_id=? and spell in ({Q})',(run,ins)).fetchone()[0]
    if not b: per.append('none'); continue
    dt=sorted({(t,g) for t,g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ?',(run,ins,b,b+120000)) if g in mem})
    e=dt[4][0] if len(dt)>=5 and dt[4][0]-dt[0][0]<60000 else b+120000; wipes+=len(dt)>=5 and dt[4][0]-dt[0][0]<60000
    dt=[x for x in dt if x[0]<=e]; deaths+=len(dt); per.append(f'{(b-s)//1000}s:{len(dt)}'); firstdeath+= [round((dt[0][0]-b)/1000)] if dt else []; secs+=(e-b)/1000
    for sp,g,k in c.execute(f'select spell,guid,killed from damage_taken where run_id=? and instance_id=? and t between ? and ? and spell in ({Q})',(run,ins,b,e)):
      if g in mem: H[sp]+=1; H[sp,'k']+=bool(k)
    for g,x in c.execute('select guid,sum(amount+absorbed) from damage_done where run_id=? and instance_id=? and t between ? and ? group by 1',(run,ins,b,e)):
      if g in mem: dmg[mem[g][0]]+=x
    P=collections.defaultdict(dict)
    for t,g,x,y,hp in c.execute('select t,guid,x,y,hp from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,ins,b,e)):
      if g in mem and hp>0: P[t//500][g]=(x/100,y/100)
    for k,q in P.items():
      for g,v in q.items():
        al+=.5; u=P.get(k-2,{}).get(g)
        if u: walk[0]+=math.dist(u,v)>1.5; walk[1]+=1
        for h,w in q.items():
          if h!=g and mem[h][1].startswith('tank'): tank.append(math.dist(v,w))
          if h!=g and mem[h][1].startswith('heal'): heal.append(math.dist(v,w))
    for g,p in c.execute("select guid,payload from event_row where run_id=? and instance_id=? and feature='avoid' and type='hazard' and t between ? and ?",(run,ins,b,e)):
      p=json.loads(p); w=p.get('what')
      if g in mem and (w in('ground','front_arc','place') or (w=='carried' and p.get('chosen')!='in_place')): M['order' if p.get('chosen')=='ordered' else 'shelter' if p.get('chosen')=='shelter' else 'own '+str(p.get('own_why'))]+=1
  am=al/60; print(f'=== {lab}: {len(per)} keys {per} alive {am:.0f} member-min, {secs:.0f} s')
  print('  hits/member-min (kills)',{S[k]:(round(H[k]/am,2),H[k,"k"]) for k in S}); print(f'  deaths {deaths} wipes {wipes} first death s median {med(firstdeath)} | walk share {walk[0]/max(1,walk[1]):.2f} | tank yd {med(tank)} healer yd {med(heal)} | moves {dict(M)}')
  print('  M/s',round(sum(dmg.values())/secs/1e6,2),{k:round(v/secs/1e6,2) for k,v in dmg.items()})
