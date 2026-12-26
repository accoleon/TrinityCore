# logged Brewmasters: the Stagger pool (its last tick, 20 ticks of half a second) and health at each Purifying Brew, on the run (tank over 4 yd/s) or standing
import importlib.util,importlib.machinery,sys,math,bisect
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']; rid=sys.argv[1]; sys.argv=['x']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
r=mc.resolve_ref(rid,mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); pl=r.players(); tank=next(g for g,p in pl.items() if 'Brewm' in p['spec'])
tk=[];hp=[];pos=[]
for e in r.events('DamageTaken','Friendlies',check=False):
    t=r.fs(e['timestamp'])
    if e.get('targetID')!=tank: continue
    if e.get('abilityGameID')==124255: tk.append((t,(e.get('unmitigatedAmount') or 0),e.get('amount',0)+e.get('absorbed',0)))
    if e.get('hitPoints') is not None and e.get('resourceActor')==2: hp.append((t,e['hitPoints'],e.get('maxHitPoints'))); pos.append((t,e.get('x',0)/100,e.get('y',0)/100))
br=[r.fs(e['timestamp']) for e in r.events('Casts','Friendlies',check=False) if e.get('sourceID')==tank and e.get('abilityGameID')==119582 and e['type']=='cast']
B=lambda v,t:v[max(0,bisect.bisect([x[0] for x in v],t)-1)]
dt=sorted(b[0]-a[0] for a,b in zip(tk,tk[1:])); print(rid,'ticks',len(tk),'median gap',dt[len(dt)//2],'brews',len(br))
run=[]
for t in br:
    k=B(tk,t); h=B(hp,t); p=[x for x in pos if t-2<=x[0]<=t+1]; sp=math.dist(p[0][1:],p[-1][1:])/max(.5,p[-1][0]-p[0][0]) if len(p)>1 else 0
    pool=k[2]*20 if t-k[0]<1.5 else 0
    x=(round(t,1),round(100*pool/(h[2] or 1)),round(100*h[1]/(h[2] or 1)),round(sp,1))
    if t<900: run.append(x)
print(' second, pool % of health, health %, yd/s:'); print(' on the run',[x for x in run if x[3]>4]); print(' standing',[x for x in run if x[3]<=4][:25])
# the pool on the first 45 s without a brew
print(' pool by second',[(s,round(100*B(tk,s)[2]*20/(B(hp,s)[2] or 1)),round(100*B(hp,s)[1]/(B(hp,s)[2] or 1))) for s in range(16,50,2) if tk and tk[0][0]<s])
