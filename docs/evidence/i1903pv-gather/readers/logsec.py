from lib import *
import math
r=ref(); pl=r.players(); act,ab=r.master()
own={a:v['petOwner'] for a,v in act.items() if isinstance(v,dict) and v.get('petOwner')}
SP={'Monk-Brewmaster':'Brew','Paladin-Holy':'HPal','Mage-Arcane':'Arc','Rogue-Subtlety':'Sub','Warlock-Demonology':'Demo'}
ev=[]
for dt in ('DamageDone','DamageTaken','Casts','Healing'):
    try:
        for e in r.events(dt,'Friendlies',check=False,resources=True): ev.append(e)
    except TypeError:
        for e in r.events(dt,'Friendlies',check=False): ev.append(e)
print(len(ev),[e for e in ev if 'x' in e][:2])
pos=C.defaultdict(list); hp={}
for e in ev:
    if 'x' not in e: continue
    a=(e['sourceID'],e.get('sourceInstance',0)) if e.get('resourceActor')==1 else (e['targetID'],e.get('targetInstance',0))
    pos[a].append((r.fs(e['timestamp']),e['x']/100,e['y']/100,100*e.get('hitPoints',0)/max(1,e.get('maxHitPoints',1))))
for a in pos: pos[a].sort()
def at(a,t,w):
    v=[p for p in pos[a] if abs(p[0]-t)<=w]
    return min(v,key=lambda p:abs(p[0]-t)) if v else None
dm=C.defaultdict(C.Counter)
for e in r.events('DamageDone','Friendlies',check=False):
    g=own.get(e.get('sourceID'),e.get('sourceID'))
    if g in pl: dm[int(r.fs(e['timestamp']))][SP[pl[g]['spec']]]+=(e.get('amount',0)+e.get('absorbed',0))/1e6
P={SP[v['spec']]:k for k,v in pl.items()}
npc=[a for a in pos if a[0] not in pl and a[0] not in own]
first={a:pos[a][0][0] for a in npc}
for s in range(8,75):
    T=at((P['Brew'],0),s+.5,1.5)
    if not T: print(s,'no tank'); continue
    ds=[]
    for a in npc:
        q=at(a,s+.5,2.0)
        if q: ds.append(math.dist(T[1:3],q[1:3]))
    eng=[a for a in npc if first[a]<=s+.5]
    print(' %d tank(%.0f,%.0f) hp%d in8 %d in15 %d seen %d engaged-ever %d | %s | %s'%(s,T[1],T[2],T[3],sum(x<=8 for x in ds),sum(x<=15 for x in ds),len(ds),len(eng),' '.join('%s %.0f'%(n,math.dist(T[1:3],q[1:3])) for n in('HPal','Arc','Sub','Demo') for q in [at((P[n],0),s+.5,2)] if q),' '.join('%s %.1f'%(a,v) for a,v in dm[s].items() if v>.05)))
