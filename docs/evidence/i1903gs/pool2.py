from common import *
import math
D=[];O=[]
import sys
for s in ours(*sys.argv[1:]):
    P=[]; pos=C.defaultdict(list)
    for t,g,f,x,y,d in s['raw']['rows']:
        if g not in s['who'] or not x: continue
        if f=='damage.taken' and d.get('spell')==1297699: P.append((t,x,y))
        if f=='avoid.hazard' and d.get('spell_id')==1297701 and d.get('hazard_x'): O.append(1); P.append((t-1,d['hazard_x'],d['hazard_y']))
        if f=='damage.taken' and d.get('spell')==1297701:
            c=[math.dist((x,y),z[1:]) for z in P if -0.2<=t-z[0]<=35]
            if c: D.append(min(c))
print('ours: ticks',len(D),'distance to the nearest pool centre, 5 percent steps',[round(v,1) for v in st.quantiles(D,n=20)],'max',round(max(D),1))
