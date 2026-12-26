"""stay.py: free damage dealers over 9 yd from the Avatar while a tomb still stands in Pulverize's area, by seconds before it lands: logs, the 36 keys before, the wave."""
from ev import *
from sec import at
from pair import pairs
import math
L,O=allsets();N=[(d+S['label'],S) for d in("ra","rb") for S in base.keys(d)]
for lab,X in(('logs',L),('before',O),('wave',N)):
    D=C.defaultdict(list)
    for n,S in X:
        for w,ms,b,land,A in pairs(S):
            tb=C.defaultdict(list)
            for r in S['dealt']:
                if r[3]==246591 and w-1<=r[0]<=land+4: tb[r[2]].append(r[0])
            for x in(-3.5,-3,-2.5,-2,-1.5):
                t=land+x;a=at(S,A,t)
                if not a or not [u for u,v in tb.items() if v[-1]>t+.4 and at(S,u,t) and math.dist(at(S,u,t),a)<12]: continue
                for g in S['members']:
                    if g in(S['tank'],S['healer']) or any(r[1]==g and r[4]==1241464 and t-2.1<r[0]<t+2.1 for r in S['taken']): continue
                    p=at(S,g,t)
                    if p and math.dist(p,a)<60: D[x].append(math.dist(p,a)>9)
    print(lab,{k:(len(v),round(st.mean(v),2)) for k,v in sorted(D.items())})
