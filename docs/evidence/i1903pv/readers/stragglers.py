import sys,json,math
import deaths as d, walks as w
from collections import defaultdict
# members 62 yd and more from the tank while nobody fights, and the seconds the tank stands until they are beside it; a gap that closes within 4 s is a nav link
out=[]
for k,s,n in w.spans:
    mem={g:x[:-2] for g,x in d.nm.items() if x.endswith(k)}; tank=[g for g,x in mem.items() if x=='Kedrel'][0]; a,b=d.T[k]+s*1000,d.T[k]+(s+n)*1000; TP=w.pos(tank,a-3000,b)
    for g,x in mem.items():
        if g==tank: continue
        far=[]
        for t,px,py in w.pos(g,a-3000,b):
            q=[z for z in TP if z[0]<=t]
            if q: far.append((t,math.dist(q[-1][1:],(px,py))))
        z=[f for f in far if f[1]>=62]
        if not z: continue
        near=next((t for t,v in far if t>z[0][0] and v<=15),None)
        if near and near-z[0][0]<4000: continue
        stand=sum((v[0]-u[0])/1000 for u,v in zip(TP,TP[1:]) if u[0]>=z[0][0] and (near is None or u[0]<=near) and math.dist(u[1:],v[1:])<1.0)
        out.append((k,x,round((z[0][0]-d.T[k])/1000),round(z[0][1]),None if near is None else round((near-z[0][0])/1000,1),round(stand,1),round((z[0][1]-12)/14-1.5,1)))
print('key member at yd_behind s_until_beside tank_stands_s ride_saves_s'); [print(*o) for o in out]
h=defaultdict(float); seen=defaultdict(dict)
for o in out: seen[(o[0],o[2]//15)][o[1]]=min(o[6],o[5])
for (k,_),v in seen.items(): h[k]+=max(0,max(v.values()))
print('seconds held that a ride saves (the slowest member, at most the tank\'s stand):',{k:round(v,1) for k,v in h.items()},'mean %.1f'%(sum(h.values())/8))
