# by place: deaths, wipes, damage a second, boss pull; ordered share; walking; distances. usage: cmp.py label=db:run ... [--from S]
import sqlite3,sys,collections,math,statistics as st,json
med=lambda v: round(st.median(v),1) if v else None
SP={71:'Arms',262:'Ele',261:'Sub',250:'Blood',65:'Holy'}; PL=('first','second','third','boss','after')
AB={1239871:'Cryo Surge',1240280:'Pulverize',1241464:'Glacial Tomb',1296519:'Rumbling Ward',1238725:'Feast',1241214:'Earth Bolt',1235125:'Hearty Bellow',1234681:'Ravenous Bellow',1234734:'Spoiled Supplies'}
CUT=560
for a in sys.argv[1:]:
  if a.startswith('--cut'): CUT=int(a.split('=')[1]); continue
  lab,db=a.split('='); db,run=db.split(':'); run=int(run)
  c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); ent=dict(c.execute('select id,entry from unit'))
  D=collections.Counter(); W=collections.Counter(); KD=collections.Counter(); dmg=collections.Counter(); sec=collections.Counter(); pulls=[]; ends=[]; F=collections.defaultdict(lambda:[0,0]); dist=collections.defaultdict(list); hits=collections.Counter(); alive=collections.Counter(); M=collections.Counter(); own=collections.Counter(); O=collections.Counter(); spec=collections.Counter(); mx20=[]; at1=[]; starts=[]
  keys=c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall()
  for kid,ins,s in keys:
    mem={g:(SP.get(sp,sp),r) for g,sp,r in c.execute('select guid,spec,role from keystone_member where keystone_run=?',(kid,))}
    end=s+CUT*1000
    bt=c.execute("select begin_ms,end_ms,end_by,reason from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and entry=241812 and begin_ms<? order by begin_ms",(run,ins,end)).fetchall()
    b0=bt[0][0] if bt else end; b1=min(bt[-1][1] or end,end) if bt else end
    if bt: pulls.append(round((b0-s)/1000)); 
    dead=c.execute("select 1 from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and entry=241812 and end_hp=0 and end_ms<?",(run,ins,end)).fetchone()
    ends.append(bool(dead))
    ph=lambda t:'first' if t<s+105000 else 'second' if t<min(b0,s+205000) else 'third' if t<b0 else 'boss' if t<=b1 else 'after'
    dt=sorted({(t,g) for t,g in c.execute("select t,guid from event_row where run_id=? and instance_id=? and type='died' and t<?",(run,ins,end)) if g in mem}) or sorted((t,g) for t,g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 and t<?',(run,ins,end)) if g in mem)
    cc=collections.Counter(ph(t) for t,g in dt); last=0
    for t,g in dt:
      if t-last>15000: starts.append((ph(t),mem[g][0],round((t-s)/1000)))
      last=t
    for p in PL: D[p]+=cc[p]; KD[p]+=cc[p]>0; W[p]+=cc[p]>=5
    ss=collections.Counter(); cr=collections.defaultdict(set)
    for t,g,u,x in c.execute('select t,guid,target,amount+absorbed from damage_done where run_id=? and instance_id=? and t<? and amount+absorbed>0',(run,ins,end)):
      if g in mem: dmg[ph(t)]+=x; spec[ph(t),mem[g][0]]+=x; k=(t-s)//1000; ss[k]+=x; cr[k].add(u)
    for k in ss: sec[ph(s+k*1000)]+=1
    if ss: mx20.append(max(sum(ss[q] for q in range(z,z+20)) for z in range(20,100))/20e6); at1.append(max(len(cr[z]) for z in range(20,100)))
    S=collections.defaultdict(dict)
    for t,g,x,y,hp in c.execute('select t,guid,x,y,hp from member_sample where run_id=? and instance_id=? and t<?',(run,ins,end)):
      if g in mem and hp>0: S[t//500][g]=(x/100,y/100)
    for k,q in S.items():
      if k*500<s+20000: continue
      p=ph(k*500)
      for g,v in q.items():
        alive[p]+=.5; u=S.get(k-2,{}).get(g)
        if u: F[p][0]+=math.hypot(v[0]-u[0],v[1]-u[1])>1.5; F[p][1]+=1
        for h,w in q.items():
          if h!=g and mem[h][1].startswith(('heal','tank')): dist[p,mem[h][1][:4]].append(math.hypot(v[0]-w[0],v[1]-w[1]))
    for t,sp,g in c.execute(f'select t,spell,guid from damage_taken where run_id=? and instance_id=? and t<? and damage+absorbed>0 and spell in ({",".join(map(str,AB))})',(run,ins,end)):
      if g in mem: hits[ph(t),AB[sp]]+=1
    for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='avoid' and type='hazard' and t<?",(run,ins,end)):
      p=json.loads(p); w=p.get('what')
      if g in mem and (w in('ground','front_arc','place') or (w=='carried' and p.get('chosen')!='in_place')):
        o='order' if p.get('chosen')=='ordered' else 'shelter' if p.get('chosen')=='shelter' else 'own'; M[ph(t),o]+=1
        if o=='own': own[p.get('own_why'),p.get('spell') or p.get('source')]+=1
    for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and payload like '%\"kind\":\"place\"%' and t<?",(run,ins,end)):
      p=json.loads(p); O[p.get('need'),p.get('state') or ty,p.get('reason') or p.get('why')]+=1
  n=max(1,len(keys)); print(f'=== {lab}: {len(keys)} keys, cut {CUT} s | boss killed {sum(ends)} | first boss pull median {med(pulls)} {sorted(pulls)}')
  print('  best 20 s',med(mx20),'at once',med(at1),'| starts',sorted(starts,key=lambda x:x[2]))
  for p in PL:
    if not sec[p]: continue
    q=lambda r:(med(dist[p,r]),round(sorted(dist[p,r])[int(.9*len(dist[p,r]))],1)) if dist[p,r] else None
    mv={o:M[p,o] for o in('order','own','shelter')}; am=alive[p]/60
    print(f'  {p:6} deaths {D[p]} keys {KD[p]} wipes {W[p]} | {dmg[p]/sec[p]/1e6:.2f} M/s '+' '.join(f'{z} {spec[p,z]/sec[p]/1e6:.2f}' for z in('Blood','Arms','Sub','Ele','Holy'))+f' | walk {F[p][0]/max(1,F[p][1]):.2f} healer {q("heal")} tank {q("tank")} | moves/member-min {sum(mv.values())/am:.1f} {mv} |',{k[1]:round(v/am,2) for k,v in hits.items() if k[0]==p and v/am>=.02})
  if own: print('  own because',own.most_common(14))
  if O: print('  orders',O.most_common(24))
