import sqlite3,json,collections
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro",uri=True)
W={'aa':(1797992527196,1797992702261,95),'ab':(1797992498649,1797992689316,100),'ad':(1797992668104,1797992842974,110)}
for k,(t0,t1,g0) in W.items():
  for c in range(3):
    for off,n,sp in((9,'Maul',1242887),(20,'Onsl',1297793),(34,'Maul',1242887),(45,'Onsl',1297793)):
      a=t0+(c*65+off-1)*1000; b=a+5500; by=collections.defaultdict(lambda:[0,1,1])
      for g,p in db.execute("select guid,payload from event where run_id=3 and guid between ? and ? and t between ? and ? and subsystem='Combat' and feature='damage' and type='taken' order by t",(g0+1,g0+4,a,b)):
        d=json.loads(p)
        if d['spell']==sp: x=by[g-g0]; x[0]+=d['damage']/d['max_hp']; x[1]=min(x[1],d['hp']/d['max_hp'])
      if by: print(k,c*65+off,n,{'- HPal War Sha Rog'.split()[g]:'%.2f>%.2f'%(x[0],x[1]) for g,x in sorted(by.items())})
