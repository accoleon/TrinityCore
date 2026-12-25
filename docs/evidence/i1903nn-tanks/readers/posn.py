# the tank's way during the stand: yards moved in each 3 s, the log's and ours
from split import *
import sqlite3,math
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24460440",cache); r=r[0] if isinstance(r,tuple) else r; R=refside("24460440"); m=next(g for g,s in R['members'].items() if s=="Monk-Brewmaster"); a=stack0(R['hits'])
P=sorted({(r.fs(e['timestamp'])-a,e['x']/100,e['y']/100) for dt in("Casts","DamageDone","Healing") for e in r.events(dt,"Friendlies",a-2,a+70) if e.get('sourceID')==m and e.get('x') is not None and e.get('resourceActor',1)==1})
def line(lab,P):
    o=[]
    for t in range(0,66,3):
        q=[p for p in P if t<=p[0]<t+3]; o.append(sum(math.dist(x[1:],y[1:]) for x,y in zip(q,q[1:])) if q else 0)
    print(f"{lab:8}",' '.join(f"{x:4.0f}" for x in o))
print('second  ',' '.join(f"{t:4}" for t in range(0,66,3))); line('log',P)
db=sqlite3.connect("/tmp/nn/w/nn.sqlite")
for o in pickle.load(open("/tmp/nn/w/nn.pk","rb")):
    if "Monk-Brewmaster" not in o['members'].values(): continue
    m=next(g for g,s in o['members'].items() if s=="Monk-Brewmaster"); a=stack0(o['hits']); s0=o['start']+a*1000
    line('ours '+o['label'],[((t-s0)/1000,x/100,y/100) for t,x,y in db.execute("select t,x,y from member_sample where guid=? and t between ? and ? order by t",(m,s0,s0+66000))])
print('log roll and jump casts',[(round(c[0]-a,1),nm(c[2],R['names'])) for c in R['casts'] if c[1]==m and nm(c[2],R['names']) in('Roll','Chi Torpedo','Clash','Transcendence','Transcendence: Transfer') and -5<c[0]-a<400])
