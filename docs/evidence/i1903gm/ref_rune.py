"""Rune of Unleashed Fire 1286970 in the references: how far the struck enemy stands from its caster, whether it was already in the fight, and how many creatures still at their spawns stood within 45 yd at each proc."""
from reflib import *
import math,re,bisect,statistics as st
sp=[]
for l in open('/tmp/gm/spawns.txt'):
    v=re.split(r'\t',l.strip())
    try: sp.append((int(v[0]),int(v[1]),float(v[2]),float(v[3]),int(v[4])))
    except Exception: pass
T=Counter();dist=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    r=ref(x);act,ab=r.master();pl=r.players()
    de=r.events("DamageTaken","Enemies",check=False);df=r.events("DamageTaken","Friendlies",check=False);ca=r.events("Casts","Enemies",check=False);cf=r.events("Casts","Friendlies",check=False)
    first={};place={};pp=defaultdict(list)
    for e in sorted(de+ca+df+cf,key=lambda e:e['timestamp']):
        w=e.get('sourceID') if e.get('resourceActor')==1 else e.get('targetID')
        if 'x' in e and w in pl: pp[w].append((e['timestamp'],e['y']/100,-e['x']/100))
        for side,k in (('t',(e.get('targetID'),e.get('targetInstance') or 1)),('s',(e.get('sourceID'),e.get('sourceInstance') or 1))):
            g=act.get(k[0],{}).get('gameID')
            if k[0] in pl or not g: continue
            first.setdefault(k,(e['timestamp'],e.get('abilityGameID')))
            if 'x' in e and ((e.get('resourceActor')==1)==(side=='s')): place.setdefault(k,(e['timestamp'],e['y']/100,-e['x']/100))
    eng=[];used=set()
    for k,(t,a) in sorted(first.items(),key=lambda z:z[1][0]):
        if k not in place or place[k][0]-t>1500: continue
        c=[(math.hypot(q[2]-place[k][1],q[3]-place[k][2]),q) for q in sp if q[1]==act[k[0]]['gameID'] and q[4]==0 and q[0] not in used]
        if c and min(c)[0]<=4: used.add(min(c)[1][0]);eng.append((t,min(c)[1]))
    own=defaultdict(list)
    for e in sorted(de,key=lambda e:e['timestamp']):
        s=e.get('sourceID');k=(e['targetID'],e.get('targetInstance') or 1)
        if e.get('abilityGameID')!=1286970:
            if s in pl and e.get('abilityGameID') not in(1310088,1310209): own[s].append((e['timestamp'],k))
            continue
        T['hits']+=1;t=e['timestamp']
        T['first event of the creature' if first[k][0]==t and first[k][1]==1286970 else 'already in the fight']+=1
        v=pp.get(s)
        if v and 'x' in e and e.get('resourceActor')!=1:
            i=bisect.bisect_left(v,(t,));q=min([v[j] for j in(i-1,i) if 0<=j<len(v)],key=lambda z:abs(z[0]-t))
            if abs(q[0]-t)<1500:
                dist.append(math.hypot(q[1]-e['y']/100,q[2]+e['x']/100))
                n=sum(tt>t+3000 and math.hypot(z[2]-q[1],z[3]-q[2])<=45 for tt,z in eng)
                T['idle creatures within 45 yd, sum']+=n;T['procs with an idle creature within 45 yd']+=n>0
        m=[z for z in own[s][-60:] if t-z[0]<=1000]
        T['struck a creature the caster hit in the last second' if any(z[1]==k for z in m) else 'struck another creature' if m else 'no own hit in the last second']+=1
print(dict(T));d=sorted(dist);print('distance median',round(st.median(d),1),'p90',round(d[int(.9*len(d))],1),'max',round(d[-1],1))
