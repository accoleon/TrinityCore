# usage: nalo.py <db> <encounter ids|all>. Per Nalorakk fight: who had a raid cooldown for each Maul / Onslaught, each member's
# lowest health % in the window (hit rows' hp) and the unabsorbed damage; the Anti-Magic Zone casts with the magic / physical damage after.
import sqlite3,json,sys,collections
db=sys.argv[1]; c=sqlite3.connect('file:%s?mode=ro'%db,uri=True)
nm=dict(c.execute('select guid,name from bot'))
ids=[r[0] for r in c.execute('select id from encounter where encounter_id=3209 and ended_ms-opened_ms>40000')] if sys.argv[2]=='all' else map(int,sys.argv[2].split(','))
for eid in ids:
  o,e,res,dif=c.execute('select opened_ms,ended_ms,result,instance_id from encounter where id=?',(eid,)).fetchone()
  mem=[r[0] for r in c.execute('select guid from encounter_player where encounter=?',(eid,))]
  print('== encounter',eid,'instance',dif,res,(e-o)//1000,'s deaths',[(nm[g],round((t-o)/1000,1),s) for g,t,s in c.execute('select guid,t_ms,spell from encounter_death where encounter=?',(eid,))])
  H=[]
  for g in mem:
    for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken'",(g,o,e+1000)):
      d=json.loads(p); H.append(((t-o)/1000,g,d))
  H.sort(key=lambda h:h[0])
  casts=[]
  for g in mem:
    for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='cooldown' and type='cast'",(g,o-3000,e)):
      s=json.loads(p).get('spell')
      if s in (31821,97462,51052): casts.append(((t-o)/1000,s,nm[g]))
  casts.sort()
  W=[]
  for t,g,d in H:
    k={1297793:'Onsl',1242887:'Maul'}.get(d['spell'])
    if not k: continue
    if k=='Maul' and 'Echo' in d['source']: continue
    if not W or W[-1][0]!=k or t-W[-1][1]>8: W.append([k,t,t])
    W[-1][2]=t
  for k,a,b in W:
    cd=[(s,round(t,1)) for t,s,n in casts if a-6<t<b+1 and s!=51052]
    r=[]
    for g in mem:
      hs=[(t,d) for t,gg,d in H if gg==g and a-0.2<=t<=b+0.5]
      if hs:
        low=min(100*d['hp']/d['max_hp'] for t,d in hs)
        r.append('%s %d%% orig %dk took %dk'%(nm[g][:7],low,sum(d['original'] for t,d in hs)/1000,sum(d['damage'] for t,d in hs)/1000))
    print('  %s %.1f cd %s | %s'%(k,a,cd,'; '.join(r)))
  for t,s,n in casts:
    if s!=51052: continue
    m=[d for tt,g,d in H if t<=tt<=t+8]
    ab=collections.Counter()
    for d in m: ab[(d['spell'],d['source'],d['school'])]+=d['original']
    print('  AMZ %.1f %s after:'%(t,n),[(k,v//1000) for k,v in ab.most_common(6)])
