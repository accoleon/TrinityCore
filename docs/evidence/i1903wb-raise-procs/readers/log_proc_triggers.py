"""Which blow of the wearer stands at the moment of a strike of Void Eruption / Acidbrood Scourge: direct ones, only periodic ones, or none; logs, by ability."""
from wl import *
import collections as C
P=(1310209,1310088)
res={p:C.Counter() for p in P};only={p:C.Counter() for p in P};hits=C.Counter();unk={p:C.Counter() for p in P}
for r in RUNS:
    try: f=ref(r);pl=f.players()
    except BaseException: continue
    if level(r)<14: continue
    A,ab=f.master();ow=f.owner();by=C.defaultdict(list);S=C.defaultdict(set)
    k=lambda e:(e.get('targetID'),e.get('targetInstance',0) or 0)
    for e in f.events('DamageDone','Friendlies',check=False):
        if e['type']!='damage': continue
        s=e['abilityGameID'];g=e['sourceID']
        if s in P: S[s,g,e['timestamp']].add(k(e))
        else: by[g].append((e['timestamp'],k(e),s,bool(e.get('tick')),g));hits[s]+=1
    for (s,g,ts),q in S.items():
        near=[x for x in by[g] if ts-60<=x[0]<=ts+5 and x[1] in q]
        d=[x for x in near if not x[3]]
        c='direct' if d else 'periodic only' if near else 'none'
        res[s][c]+=1
        if c=='periodic only':
            for a in {x[2] for x in near}: only[s][ab.get(a)]+=1
for p in P: print(p,res[p],only[p].most_common(15))
