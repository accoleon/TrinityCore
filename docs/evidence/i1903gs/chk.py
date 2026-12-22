"""The short check: pool distance of the ticks, rows of target.reach, swing spacing of the two hands, Soothe, factors of the first stand."""
from common import *; import math,sys; from clean import window
f=sys.argv[1]
for s in ours(f):
    W=crowd(s)[2]; w=window(s); print(s['name'],'stands',W,'window',w)
    n=C.defaultdict(list)
    for t,g,ty,x,y,d in s['raw']['rows']:
        if ty=='target.reach': n[s['who'][g]].append((round(t,1),d.get('in_reach'),d.get('hazard_escape'),round(d.get('victim_yd',0),1)))
    for k,v in n.items(): print('reach',k,len(v),v[:14])
    print('first deaths',sorted((round(b[0][0],1),s['who'][p]) for p,b in s['dead'].items() if b))
    for p,sp in s['who'].items():
        c=[x for x in s['P'] if x[1]==p and w and w[0]<=x[0]<w[1]]
        D=sum(r[4] for r in s['D'] if r[1]==p and w and w[0]<=r[0]<w[1])
        a=sum(1 for q in range(int(w[0]*10),int(w[1]*10)) if alive(s,p,q/10))/10
        print(sp,'dps %.0fk over living %.1f s, casts %d'%(D/1e3/max(a,.1),a,len(c)),'Soothe',sum(x[3]=='Soothe' for x in c),'Shiv',sum(x[3]=='Shiv' for x in c))
