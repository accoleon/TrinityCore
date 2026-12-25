from split import *
import sqlite3
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24460440",cache); r=r[0] if isinstance(r,tuple) else r; R=refside("24460440"); N=R['names']; m=next(g for g,s in R['members'].items() if s=="Monk-Brewmaster"); a=stack0(R['hits'])
SRC=R['members']; L=Counter();LR=Counter();by=Counter()
for e in r.events("Healing","Friendlies",a,a+60):
    if e.get('targetID')==m and e['type']=='heal':
        k=nm(e['abilityGameID'],N); L[k]+=e.get('amount',0)/6e4; LR[k]+=(e.get('amount',0)+e.get('overheal',0))/6e4; by[SRC.get(e.get('sourceID'),'other')]+=e.get('amount',0)/6e4
print('log healing on the monk, effective by source',{k:round(v) for k,v in by.items()})
A={}
for b in ("/tmp/nn/w/nfw","/tmp/nn/w/nn"):
    O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite'); db.execute("create index if not exists hd on heal_done(t)"); A[b[-3:]]=[]
    for o in O:
        if "Monk-Brewmaster" not in o['members'].values(): continue
        m=next(g for g,s in o['members'].items() if s=="Monk-Brewmaster"); a=stack0(o['hits']); lo,hi=o['start']+a*1000,o['start']+(a+60)*1000
        E=Counter();Q=Counter();by=Counter()
        for g,s,am,ef in db.execute("select h.guid,h.spell,h.amount,h.effective from heal_done h join unit u on u.id=h.target where u.guid like ? and h.t between ? and ?",('Player-%-'+format(m,'X').zfill(8),lo,hi)):
            k=nm(s or 0,N); E[k]+=(ef or 0)/6e4; Q[k]+=(am or 0)/6e4; by[o['members'].get(g,'other')]+=(ef or 0)/6e4
        A[b[-3:]].append((o['label'],E,Q)); print(b[-3:],o['label'],{k:round(v) for k,v in by.items()})
ks=sorted(set(L)|{k for v in A.values() for x in v for k in x[1]},key=lambda k:-max(L[k],max(x[2][k] for v in A.values() for x in v)))[:28]
print('spell | log effective/raw |',' | '.join(n+':'+','.join(x[0] for x in v) for n,v in A.items()))
for k in ks: print(f"{k[:28]:29}{L[k]:5.0f}/{LR[k]:<5.0f}|",' | '.join(' '.join(f"{x[1][k]:4.0f}/{x[2][k]:<4.0f}" for x in v) for v in A.values()))
print('sum',round(sum(L.values())),round(sum(LR.values())),[[(round(sum(x[1].values())),round(sum(x[2].values()))) for x in v] for v in A.values()])
