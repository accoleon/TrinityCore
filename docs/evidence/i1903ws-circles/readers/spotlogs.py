"""spotlogs.py: strikes at the players' places as a cast began, in the stored logs: hit and spared players by their distance from the nearest place at the strike.
Poison Spear Volley 1246986 -> 1247030 (begin + 3 s), Raging Squall 1235623 -> 1235635 (its hits' own time)."""
from logbase import *
for cast,strike,after,name in ((1246986,1247030,3.0,'Poison Spear Volley'),(1235623,1235635,None,'Raging Squall')):
    out=[]; ncast=nh=0; lag=[]
    for run in RUNS:
        try: L=Log(run)
        except Exception as x: continue
        B=[L.t(e) for e in L.ev('Casts','Enemies',None,None) if e.get('abilityGameID')==cast and e['type']=='begincast']
        E=[L.t(e) for e in L.ev('Casts','Enemies',None,None) if e.get('abilityGameID')==cast and e['type']=='cast']
        H=[(L.t(e),e['targetID']) for e in L.ev('DamageTaken','Friendlies',None,None) if e.get('abilityGameID')==strike and e.get('targetID') in L.pl]
        nh+=len(H)
        for b in B:
            if not any(0<x-b<4.5 for x in E): continue
            ncast+=1; hs={g:t for t,g in H if 0<t-b<6}; lag+=[round(t-b,2) for t in hs.values()]
            at=b+(after or (sorted(hs.values())[0]-b if hs else 4.0))
            spots=[p for g in L.pl if (p:=L.at(g,b,.7))]
            if len(spots)<4: continue
            for g in L.pl:
                p=L.at(g,at,.45)
                if p: out.append((min(math.dist(p,s) for s in spots),g in hs,L.spec(g),run,round(b,1)))
    out.sort()
    print(f'== {name}: casts {ncast}, hits {nh}, seconds from begin to hit {sorted(lag)}')
    print('hits at yd',[(round(o[0],1),o[2]) for o in out if o[1]])
    for lo in range(0,10): 
        v=[o for o in out if lo<=o[0]<lo+1]; print(f'  {lo}-{lo+1} yd: hit {sum(o[1] for o in v)} spared {sum(not o[1] for o in v)}')
