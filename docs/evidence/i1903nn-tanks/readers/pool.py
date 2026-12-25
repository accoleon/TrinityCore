from split import *
import sqlite3,json
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24460440",cache); r=r[0] if isinstance(r,tuple) else r; R=refside("24460440"); N=R['names']; m=next(g for g,s in R['members'].items() if s=="Monk-Brewmaster"); a=stack0(R['hits'])
bins=range(-6,78,6)
def row(lab,f): print(f"  {lab:24}",' '.join(f"{f(t):5.0f}" for t in bins))
AB=[(r.fs(e['timestamp'])-a,nm(e['abilityGameID'],N),e.get('amount',0)) for e in r.events("Healing","Friendlies",a-10,a+90) if e.get('targetID')==m and e['type']=='absorbed']
DT=[(r.fs(e['timestamp'])-a,nm(e['abilityGameID'],N),e.get('amount',0),e.get('unmitigatedAmount',0),e.get('hitType')) for e in r.events("DamageTaken","Friendlies",a-10,a+90) if e.get('targetID')==m]
print('per 6 s, thousands a second; columns',list(bins)); print('log absorbs by spell /s 0-60:',{k:round(v) for k,v in Counter({k:sum(x[2] for x in AB if x[1]==k and 0<=x[0]<60)/6e4 for k in {x[1] for x in AB}}).most_common(12)})
row('staggered in',lambda t:sum(x[2] for x in AB if x[1]=='Stagger' and t<=x[0]<t+6)/6e3)
row('tick % max hp (mean)',lambda t:(lambda v:10*100*sum(v)/max(1,len(v))/1.288e6)([x[3] for x in DT if x[1]=='Stagger' and t<=x[0]<t+6]))
row('swings that hit',lambda t:sum(x[1]=='Melee' and x[4] not in(7,8,0,None) for x in DT if t<=x[0]<t+6)); row('swings',lambda t:sum(x[1]=='Melee' for x in DT if t<=x[0]<t+6)); print('  log hit types',Counter(x[4] for x in DT if x[1]=='Melee' and 0<=x[0]<60))
b="/tmp/nn/w/nn"; O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite')
for o in O:
    if "Monk-Brewmaster" not in o['members'].values(): continue
    m=next(g for g,s in o['members'].items() if s=="Monk-Brewmaster"); a=stack0(o['hits']); s0=o['start']+a*1000
    q=[((t-s0)/1000,nm(s or 0),sg or 0,og or 0,oc,ab) for t,s,sg,og,oc,ab in db.execute("select t,spell,staggered,original,outcome,absorbs from damage_taken where guid=? and t between ? and ?",(m,s0-10000,s0+90000))]
    print('ours',o['label']); row('staggered in',lambda t:sum(x[2] for x in q if t<=x[0]<t+6)/6e3); row('tick x10 % max hp',lambda t:(lambda v:10*100*sum(v)/max(1,len(v))/1.288e6)([x[3] for x in q if x[1]=='Stagger' and t<=x[0]<t+6])); row('swings that hit',lambda t:sum(x[1]=='Melee' and x[4] in('normal','crit','block') for x in q if t<=x[0]<t+6)); row('swings',lambda t:sum(x[1]=='Melee' for x in q if t<=x[0]<t+6))
    A=Counter()
    for x in q:
        if 0<=x[0]<60 and x[5]:
            try:
                for k in json.loads(x[5]): A[nm(k[0] if isinstance(k,list) else k.get('spell'))]+=(k[1] if isinstance(k,list) else k.get('amount',0))/6e4
            except Exception as e: A[str(x[5])[:30]]+=0
    print('  absorbs',{k:round(v) for k,v in A.most_common(8)})
    c=Counter()
    for t,p in db.execute("select t,payload from event_row where guid=? and type='stagger_cleared' and t between ? and ?",(m,s0,s0+60000)):
        p=json.loads(p); c[nm(p.get('spell') or 0)]+=(p.get('cleared') or p.get('amount') or 0)/6e4
    print('  cleared /s',{k:round(v) for k,v in c.most_common()})
