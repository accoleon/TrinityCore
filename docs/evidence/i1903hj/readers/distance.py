import sys; sys.path.insert(0,'.')
from lib import *
import collections as Co,math,statistics as st
P=Co.Counter()
E=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    if lv<20: continue
    r=ref(x);pl=r.players()
    g=[a for a,i in pl.items() if i['spec'].endswith('Arms')]
    if not g: continue
    g=g[0]
    C=[(r.fs(e['timestamp']),e.get('x'),e.get('y')) for e in r.events("Casts","Friendlies",check=False) if e.get('sourceID')==g and e['type']=='cast' and e['abilityGameID']==845 and 'x' in e]
    D=[e for e in r.events("DamageTaken","Enemies",check=False) if e.get('sourceID')==g and e.get('abilityGameID') in(1464,1269383,445579,845,7384,12294,1)]
    if not E: E=[{k:v for k,v in D[50].items()}]; print(E)
    for t,cx,cy in C:
        for e in D:
            u=r.fs(e['timestamp'])-t
            if -.1<u<.9 and 'x' in e and (e.get('resourceActor')==2): 
                P[e['abilityGameID'],min(12,int(math.hypot(e['x']-cx,e['y']-cy)/100))]+=1
    print(x,len(C),len(D))
for a in(845,1464,1269383,445579,7384,12294): print(a,[P[a,i] for i in range(13)])
