"""Does a retail item area proc strike a creature that is not in the fight? For each reference creature matched to its spawn: the procs whose centre (a proc that hit one creature: that creature's place) lay within the splash of the still standing creature more than 3 s before its first event (left alone), and the creatures whose first event is the proc (struck)."""
from reflib import *
import math,re
sp=[]
for l in open('/tmp/gm/spawns.txt'):
    v=re.split(r'[\t|]+',l.strip().strip('|'));v=[z.strip() for z in v]
    try: sp.append((int(v[0]),int(v[1]),float(v[2]),float(v[3]),int(v[4])))
    except Exception: pass
print('spawns',len(sp))
RAD={1310209:10.0,1310088:float(sys.argv[1]) if len(sys.argv)>1 else 8.0}
tot=Counter()
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    r=ref(x);act,ab=r.master();pl=r.players()
    de=r.events("DamageTaken","Enemies",check=False);df=r.events("DamageTaken","Friendlies",check=False);ca=r.events("Casts","Enemies",check=False)
    first={};place={}
    for e in sorted(de+ca+df,key=lambda e:e['timestamp']):
        for side,k in (('t',(e.get('targetID'),e.get('targetInstance') or 1)),('s',(e.get('sourceID'),e.get('sourceInstance') or 1))):
            g=act.get(k[0],{}).get('gameID')
            if k[0] in pl or not g: continue
            first.setdefault(k,(e['timestamp'],e.get('abilityGameID')))
            if 'x' in e and ((e.get('resourceActor')==1)==(side=='s')): place.setdefault(k,(e['timestamp'],e['y']/100,-e['x']/100))
    eng={};used=set()
    for k,(t,a) in sorted(first.items(),key=lambda z:z[1][0]):
        g=act[k[0]]['gameID']
        if k not in place or place[k][0]-t>1500: continue
        c=[(math.hypot(q[2]-place[k][1],q[3]-place[k][2]),q) for q in sp if q[1]==g and q[4]==0 and q[0] not in used]
        if not c: continue
        d,q=min(c)
        if d<=4: used.add(q[0]);eng[q[0]]=(t,a,q)
    by=defaultdict(list)
    for e in de:
        if e.get('abilityGameID') in RAD: by[(e['abilityGameID'],e['timestamp']//60,e.get('sourceID'))].append(e)
    left=Counter()
    for (a,_,_),v in by.items():
        if len(v)!=1 or 'x' not in v[0] or v[0].get('resourceActor')==1: continue
        e=v[0];p=(e['y']/100,-e['x']/100)
        for gid,(t,_,q) in eng.items():
            d=math.hypot(q[2]-p[0],q[3]-p[1])
            if e['timestamp']<t-3000 and d<=RAD[a]-1.5: left[(a,gid)]+=1;tot[ab.get(a),'left alone (proc,creature)']+=1
    for a in RAD: tot[ab.get(a),'creatures left alone']+=sum(k[0]==a for k in left)
    for gid,(t,a,q) in eng.items():
        if a in RAD: tot[ab.get(a),'struck first, at its spawn']+=1
    tot['matched creatures']+=len(eng)
for k,v in tot.items(): print(k,v)
