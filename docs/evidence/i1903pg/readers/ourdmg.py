import sqlite3,json,collections,statistics as st
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro&immutable=1",uri=True)
W={'aa':(1797992527196,1797992702261,95),'ab':(1797992498649,1797992689316,100),'ad':(1797992668104,1797992842974,110)}
N={1:'melee',1242887:'Maul',1243408:'Fury',1297793:'Onsl',1297797:'Slam',1255577:'Slash'}
A=collections.defaultdict(list); lowest=collections.defaultdict(lambda:(1.0,0,None))
for k,(t0,t1,g0) in W.items():
  tot=collections.Counter()
  for t,g,p in db.execute("select t,guid,payload from event where run_id=3 and guid between ? and ? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken' order by t",(g0,g0+4,t0,t1)):
    d=json.loads(p); role='TDK HPal War Sha Rog'.split()[g-g0]; sp=d['spell']; n=N.get(sp,str(sp)+d['source'][:12])
    A[(n,role)].append((d['original'],d['damage'],d['own_absorbed'],d['absorbed'],d['max_hp'],d['hp']/d['max_hp']))
    tot[(role,n)]+=d['damage']
    f=(d['hp'])/d['max_hp']
    if f<lowest[(k,role)][0]: lowest[(k,role)]=(round(f,2),round((t-t0)/1000),n)
  print(k,{f"{a}/{b}":f"{v/1e6:.1f}M" for (a,b),v in tot.most_common(14)})
for x,v in sorted(A.items()): 
  if len(v)>2: print(x,len(v),'orig %d dmg %d own %d abs %d maxhp %d'%tuple(st.median(z) for z in list(zip(*v))[:5]))
print(dict(lowest))
