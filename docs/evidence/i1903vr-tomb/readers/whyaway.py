"""whyaway.py SET...: each free damage dealer over 9 yd from the Avatar 2.5 s before Pulverize lands while a tomb stands in its area: where it stood 4.2 s before, when it began its walk out, whether it stayed for a prison."""
import sys
from ev import *
from sec import at
from pair import pairs
import math
N=C.Counter();ex=[];wk=[];dm=[]
for d in sys.argv[1:]:
    for S in base.keys(d):
        for w,ms,b,land,A in pairs(S):
            tb=C.defaultdict(list)
            for r in S['dealt']:
                if r[3]==246591 and w-1<=r[0]<=land+4: tb[r[2]].append(r[0])
            t=land-2.5;a=at(S,A,t)
            T=[u for u,v in tb.items() if v[-1]>t+.4 and at(S,u,t) and math.dist(at(S,u,t),a)<12] if a else []
            if not T: continue
            for g in S['members']:
                if g in(S['tank'],S['healer']) or any(r[1]==g and r[4]==1241464 and t-2.1<r[0]<t+2.1 for r in S['taken']): continue
                p=at(S,g,t)
                if not p or math.dist(p,a)>=60: continue
                N['free']+=1
                if math.dist(p,a)<=9: N['near']+=1;continue
                N['away']+=1
                E=[(x[0]-land,x[4]) for x in S['ev'] if x[1]==g and x[3]=='hazard' and land-5<=x[0]<=t+.3]
                gr=next((round(k,1) for k,q in E if q.get('what')=='ground' and q.get('spell_id')==1240280),None);sy=next((round(k,1) for k,q in E if q.get('what')=='stay_for_prison'),None)
                path=next((q.get('path_yd') for k,q in E if q.get('what')=='ground' and q.get('spell_id')==1240280),None)
                p0,a0=at(S,g,land-4.2),at(S,A,land-4.2);d0=math.dist(p0,a0) if p0 and a0 else -1
                rel=next((round(x[0]-land,1) for x in reversed(S['ev']) if x[1]==g and x[3]=='hazard' and x[4].get('what')=='root_ended' and w-2<x[0]<land),None)
                k='stood over 9 yd as the cast began' if d0>9 else 'no escape row' if gr is None else 'left at once (over 3.7 s)' if gr<-3.7 and sy is None else 'freed after the cast began, left without a stay' if sy is None and rel is not None and abs(rel-gr)<.6 else 'left without a stay later' if sy is None else 'stayed, then left'
                N[k]+=1;ex.append((d+S['label'],round(land),S['members'][g][1],k,'was at',round(d0),'now',round(math.dist(p,a)),'left',gr,'path',path and round(path,1),'stay',sy,'root ended',rel,'nearest tomb',round(min(math.dist(at(S,u,land-4.2) or at(S,u,t),p0 or p) for u in T))))
print(N);print(*ex,sep='\n')
