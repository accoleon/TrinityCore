from ev import *
from sec import at
from pair import pairs
import math
L,O=allsets()
for name,S in O:
    for w,ms,b,land,A in pairs(S):
        hits={r[1] for r in S['taken'] if r[4]==1240280 and abs(r[0]-land)<1 and r[1]!=S['tank']}
        if not hits: continue
        tb=C.defaultdict(list)
        for r in S['dealt']:
            if r[3]==246591 and w-1<=r[0]<=land+6: tb[r[2]].append(r)
        for g in hits:
            sp='' if g not in S['members'] else S['members'][g][1]
            # its tomb: the one nearest to it by samples
            c=[(math.dist(at(S,u,w+.5) or (0,0),at(S,g,w+.5) or (9e9,0)),u) for u in tb]
            if not c: print(name,round(land),sp,'no tomb struck');continue
            u=min(c)[1];rs=tb[u]
            by=C.defaultdict(lambda:C.Counter())
            for r in rs: by[S['members'][r[1]][1]][int(r[0]-land)]+=round(r[5]/1e3)
            others=C.Counter()
            for v,q in tb.items():
                if v!=u:
                    for r in q: others[int(r[0]-land)]+=round(r[5]/1e3)
            print(name,round(land),sp,'root +%.1f'%(w-land),'before',round(sum(r[5] for r in rs if r[0]<land)/1e3),'all',round(sum(r[5] for r in rs)/1e3),{k:dict(v) for k,v in by.items()},'| others',len(tb)-1,dict(sorted(others.items())))
