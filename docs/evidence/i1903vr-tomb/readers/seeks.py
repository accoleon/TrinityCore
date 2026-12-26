"""seeks.py SET...: for each Pulverize that finds a member held by a tomb: when the party was sent to shelter and when the storm began, before the landing; health of
the tombs, who strikes them each second, thousands; the dealers' distance to the nearest tomb."""
import sys
from ev import *
from sec import at
from pair import pairs
import math
tot=C.defaultdict(lambda:C.defaultdict(float));n=C.Counter()
for d in sys.argv[1:]:
    for S in base.keys(d):
        for w,ms,b,land,A in pairs(S):
            sh=[x[0]-land for x in S['ev'] if x[3]=='phase' and x[4].get('result')=='seek' and w-12<=x[0]<=land+3]
            wind=[r[0]-land for r in S['taken'] if r[4]==1309964 and w-12<=r[0]<=land+6]
            tb=[u for u in S['pos'] if S['unit'].get(u,(0,))[0]==246591 and at(S,u,w+1,1.5)]
            k='seek before the landing' if sh else 'no seek';n[k]+=1
            for r in S['dealt']:
                if r[3]==246591 and w-1<=r[0]<=land: tot[k][int(r[0]-land)]+=r[5]
            if sh or any(r[4]==1240280 and r[1]!=S['tank'] and abs(r[0]-land)<1 for r in S['taken']):
                print(d+S['label'],round(land),'seek',[round(x,1) for x in sh],'storm ticks from',wind and round(min(wind),1),'tombs',len(tb),'max health k',[round(S['pos'][u][0][4]/1e3) for u in tb][:1],'last tick of each hold',sorted(round(m[1]-land,1) for m in ms.values()))
for k in n: print(k,n[k],{s:round(v/n[k]/1e3) for s,v in sorted(tot[k].items())})
