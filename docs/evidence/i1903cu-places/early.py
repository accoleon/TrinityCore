# member places before and on The Hoardmonger at the death starters' hits, by set
import sqlite3,sys,collections,math,bisect,statistics as st
S={1238725:'Feast of Misery',1241214:'Earth Bolt',1235125:'Hearty Bellow',1234681:'Ravenous Bellow',1234734:'Spoiled Supplies'}
med=lambda v: round(st.median(v),1) if v else None
T=collections.defaultdict(list); U=collections.Counter(); H=collections.Counter(); K=collections.Counter(); place=collections.defaultdict(lambda: collections.defaultdict(list))
dr=[]
for a in sys.argv[1:]:
  db,run=(a.split(':')+['4'])[:2]; run=int(run)
  c=sqlite3.connect(f'file:{db}?mode=ro&immutable=1',uri=True)
  un={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
  for kid,ins,s0 in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    mem={g:r for g,r in c.execute('select guid,role||spec from keystone_member where keystone_run=?',(kid,))}
    pos={g:[] for g in mem}
    for t,g,x,y,hp in c.execute('select t,guid,x,y,hp from member_sample where run_id=? and instance_id=? order by t',(run,ins)):
      if g in pos: pos[g].append((t,x/100,y/100,hp))
    ts={g:[p[0] for p in v] for g,v in pos.items()}
    def at(g,t):
      i=bisect.bisect(ts[g],t)-1
      return pos[g][i] if i>=0 and t-pos[g][i][0]<4000 else None
    bt=[(b,e) for b,e in c.execute("select begin_ms,end_ms from creature_combat cc join unit u on u.id=cc.unit where run_id=? and instance_id=? and entry=241812 order by begin_ms",(run,ins))]
    b0=bt[-1][0] if bt else s0+400000; b1=(bt[-1][1] or b0+290000) if bt else b0
    for t,g,sp,src,x,y,d,ab,hr,mh,k in c.execute('select t,guid,spell,source,x,y,damage,absorbed,hp,max_hp,killed from damage_taken where run_id=? and instance_id=? and t<=? and damage+absorbed>0',(run,ins,b1)):
      if g not in mem or not mh: continue
      ph='first' if t<s0+105000 else 'second' if t<s0+205000 else 'third' if t<b0 else 'boss'
      e=un.get(src,(0,'?'))
      U[ph,e[1],sp]+=d/mh; H[ph,e[1],sp]+=1
      if k: K[ph,e[1],sp]+=1
      if sp in S:
        o={h:math.hypot(p[1]-x/100,p[2]-y/100) for h in mem if h!=g for p in [at(h,t)] if p and p[3]>0}
        he=[v for h,v in o.items() if mem[h].startswith('heal')]
        T[sp].append((min(o.values()) if o else 99,he[0] if he else None,(d+ab)/mh*100,k))
    # spread of the party in time by phase: share of seconds a living member is >30/40 yd of the healer
    hl=[g for g in mem if mem[g].startswith('heal')][0]; tk=[g for g in mem if mem[g].startswith('tank')][0]
    for ph,f,z in (('first',s0+20000,s0+105000),('second',s0+105000,s0+205000),('third',s0+205000,b0),('boss',b0,b1)):
      for t in range(f,z,1000):
        h=at(hl,t);k=at(tk,t)
        for g in mem:
          p=at(g,t)
          if not p or p[3]<=0: continue
          if h and h[3]>0 and g!=hl: place[ph]['heal'].append(math.hypot(p[1]-h[1],p[2]-h[2]))
          if k and k[3]>0 and g!=tk: place[ph,mem[g]]['tank'].append(math.hypot(p[1]-k[1],p[2]-k[2]))
for sp,v in T.items():
  print(S[sp],'hits',len(v),'killed',sum(bool(r[3]) for r in v),'size%',med([r[2] for r in v]),'nearest median',med([r[0] for r in v]),'<4 yd',round(sum(r[0]<4 for r in v)/len(v),2),'healer yd',med([r[1] for r in v if r[1] is not None]),'>40',round(sum((r[1] or 0)>40 for r in v)/len(v),3))
for ph in ('first','second','third','boss'):
  print('--',ph,'party health taken as share of a member, top:'); 
  for (p,n,s),x in [z for z in U.most_common() if z[0][0]==ph][:14]: print('  ',n,s,'health bars',round(x,1),'hits',H[p,n,s],'kills',K[p,n,s])
  v=place[ph]['heal']; print('   healer distance median',med(v),'>30',round(sum(x>30 for x in v)/max(1,len(v)),3),'>40',round(sum(x>40 for x in v)/max(1,len(v)),3))
  print('   to tank',{k[1]:(med(q['tank']),round(st.quantiles(q['tank'],n=10)[8],1)) for k,q in place.items() if k[0]==ph and len(k)==2 and isinstance(k,tuple) and q['tank']})
