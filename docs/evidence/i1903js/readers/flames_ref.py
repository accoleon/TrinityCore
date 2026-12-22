"""flames_ref.py REF..: Volatile Flames 1309931 on each player of stored retail runs: unmitigated, taken + absorbed, health, buffs; farthest victims from Nanea; the seconds from each Volatile Totem cast to its first tick and from first to last tick; places of the totems from her"""
import sys,math,bisect
from refmat import *
far=[]; fa=[]; la=[]; tp=[]; kills=C.Counter()
for sel in sys.argv[1:]:
    r=ref(sel); act,ab=r.master(); pl=r.players(); gid=lambda a: act.get(a,{}).get('gameID'); sp={g:i['spec'] for g,i in pl.items()}
    H=C.defaultdict(list); N=[]; K=C.defaultdict(list); hp={}; casts=[]
    for e in r.events('Casts','Enemies',0,2000,check=False):
        if gid(e.get('sourceID'))==244889 and e.get('x') is not None: N.append((r.fs(e['timestamp']),e['y']/100,-e['x']/100))
        if e.get('abilityGameID')==1309925 and e['type']=='cast': casts.append(r.fs(e['timestamp']))
    for e in r.events('DamageTaken','Friendlies',0,2000,check=False):
        if e.get('abilityGameID')!=1309931 or e.get('type')!='damage' or e.get('targetID') not in pl: continue
        t=r.fs(e['timestamp']); H[e['targetID']].append((e.get('unmitigatedAmount',0),e.get('amount',0)+e.get('absorbed',0)+(e.get('overkill') or 0))); K[(e['sourceID'],e.get('sourceInstance') or 0)].append(t)
        if e.get('resourceActor')==2 and e.get('maxHitPoints'): hp[e['targetID']]=e['maxHitPoints']
        if e.get('x') is not None and N and e.get('resourceActor')==2: far.append((round(min((abs(n[0]-t),math.dist((e['y']/100,-e['x']/100),n[1:])) for n in N)[1]),sel,round(t),sp[e['targetID']]))
    for c0 in casts:
        q=[v for v in K.values() if 0<min(v)-c0<20]; fa+=[round(min(v)-c0,1) for v in q]; la+=[round(max(v)-min(v),1) for v in q]
    for e in r.events('DamageDone','Friendlies',0,2000,check=False):
        if gid(e.get('targetID'))==272074 and e.get('x') is not None and e.get('resourceActor')==2 and N:
            t=r.fs(e['timestamp']); tp.append(((sel,e['targetID'],e.get('targetInstance')),round(min((abs(n[0]-t),math.dist((e['y']/100,-e['x']/100),n[1:])) for n in N)[1],1)))
    print(sel,{sp[g]:(f"n {len(v)} raw {mpc.med([a for a,b in v if a])/1e3:.0f} taken {mpc.med([b for a,b in v if a])/1e3:.0f}",round(hp.get(g,0)/1e3)) for g,v in H.items()})
far.sort(); print('farthest victims',far[-8:]); print('first tick after the cast',sorted(C.Counter(round(x) for x in fa).items()),'first to last',sorted(C.Counter(round(x,0) for x in la).items()))
d=dict(tp[::-1]); print('totem yards from her',sorted(d.values()))
