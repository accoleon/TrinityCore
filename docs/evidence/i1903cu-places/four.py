# what members did at each of the four abilities' hits, after The Hoardmonger. usage: four.py lbl=db[:run] ...
import sqlite3,sys,collections,math,bisect,statistics as st
S={1239871:'Cryo Surge',1240280:'Pulverize',1241464:'Glacial Tomb',1296519:'Rumbling Ward'}
def med(v): return round(st.median(v),1) if v else None
T=collections.defaultdict(list); mins=0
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
    dmg=c.execute(f'select t,guid,spell,source,x,y,damage,absorbed,max_hp,killed from damage_taken where run_id=? and instance_id=? and spell in ({",".join(map(str,S))}) order by t',(run,ins)).fetchall()
    for t,g,sp,src,x,y,d,ab,mh,k in dmg:
      if g not in mem: continue
      x/=100;y/=100
      oth=[(math.hypot(p[1]-x,p[2]-y),h) for h in mem if h!=g for p in [at(h,t)] if p and p[3]>0]
      near=min(oth)[0] if oth else 99
      tank=[o for o,h in oth if mem[h].startswith('tank')]; heal=[o for o,h in oth if mem[h].startswith('heal')]
      p=at(g,t-2000); q=at(g,t); mv=math.hypot(p[1]-q[1],p[2]-q[2])/2 if p and q else None
      T[sp].append((db,ins,t,g,mem[g],near,tank[0] if tank else None,heal[0] if heal else None,(d+ab)/mh*100 if mh else 0,k,mv))
for sp,v in T.items():
  print('==',S[sp],'hits',len(v),'killed',sum(bool(r[9]) for r in v),'median size %',med([r[8] for r in v]))
  print('  by role',{r:n for r,n in collections.Counter(x[4] for x in v).most_common()})
  print('  nearest member yd: <4',round(sum(r[5]<4 for r in v)/len(v),2),'<8',round(sum(r[5]<8 for r in v)/len(v),2),'median',med([r[5] for r in v]))
  print('  to tank median',med([r[6] for r in v if r[6] is not None]),'to healer median',med([r[7] for r in v if r[7] is not None]),'healer > 30',round(sum((r[7] or 0)>30 for r in v)/len(v),2),'moving(yd/s) median',med([r[10] for r in v if r[10] is not None]))
  # members struck per landing
  L=collections.Counter((r[0],r[1],r[2]) for r in v); print('  members per landing',sorted(collections.Counter(L.values()).items()))
