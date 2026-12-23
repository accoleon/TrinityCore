import sqlite3,json,collections,math
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro",uri=True)
W={'aa':(1797992527196,1797992702261,95),'ab':(1797992498649,1797992689316,100),'ad':(1797992668104,1797992842974,110)}
D=[];n=0
for k,(t0,t1,g0) in W.items():
  for t,g,x,y,p in db.execute("select t,guid,x,y,payload from event where run_id=3 and guid between ? and ? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken' and payload like '%\"spell\":1242887,%'",(g0+1,g0+4,t0,t1)):
    r=db.execute("select x,y from event where run_id=3 and guid=? and x is not null order by abs(t-?) limit 1",(g0,t)) if 0 else db.execute("select x,y,t from event where run_id=3 and guid=? and t between ? and ? and x is not null order by abs(t-?) limit 1",(g0,t-1500,t+1500,t))
    r=r.fetchone()
    if r: D.append(math.hypot(x-r[0],y-r[1]))
D.sort(); print('member struck by Maul: yards to tank',[round(d,1) for d in D]); print('within 6.5',sum(d<=6.5 for d in D),'within 8',sum(d<=8 for d in D),'of',len(D))
for t,p in db.execute("select t,payload from event where run_id=3 and type='cooldown_plan' and payload like '%heal_per_sec%' and t between 1797992490000 and 1797992800000"): print(json.loads(p)['heal_per_sec'],json.loads(p)['absorb'],end=' | ')
print()
c=collections.Counter()
for t,g,p in db.execute("select t,guid,payload from event where run_id=3 and subsystem='Combat' and feature='cooldown' and type='cast' and payload like '%51052%'"):
    d=json.loads(p)
    if d['spell']!=51052: continue
    q=collections.Counter()
    for (pp,) in db.execute("select payload from event where run_id=3 and guid between ? and ? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken'",(g,g+4,t,t+8000)):
        e=json.loads(pp); q[('phys' if e.get('school',1)==1 else 'magic')]+=e.get('original',0); q[(e['source'][:18],e['spell'],e.get('school'))]+=e.get('original',0)
    tot=q['phys']+q['magic']; print(g,'enc' if d['encounter'] else 'trash','magic share %.2f'%(q['magic']/max(tot,1)),[(a,round(b/1e3)) for a,b in q.most_common(5) if not isinstance(a,str)])
