"""death.py FILE.sqlite label second member-spec: the member's last 12 s: hits by ability with health after, its health, distance to healer and tank, its and the healer's casts, the healer's position orders, defensive events."""
from hunger import *
import math
from lows import nm,near
p,l,T,spec=sys.argv[1:5];T=float(T)
for K in keys(p):
    if K['label'].split()[1]!=l: continue
    g=next(x for x,(n,s,r) in K['members'].items() if SP.get(s,'')==spec);he=next(x for x,(n,s,r) in K['members'].items() if r=='healer');ta=next(x for x,(n,s,r) in K['members'].items() if r=='tank')
    dt=next(t for t,x in K['dead'] if x==g and abs(t-T)<3);print('==',K['label'],spec,'dead at',round(dt,1))
    L=[]
    for x in K['taken']:
        if x[1]==g and dt-12<=x[0]<=dt+.2 and x[9]: L.append((x[0],f"hit {nm(K,x[4])} {x[5]/x[9]:.0%} absorbed {x[6]/x[9]:.0%} -> {(x[8] or 0)/x[9]:.0%} of {x[9]}"))
    t=dt-12
    while t<=dt:
        a,b,c=near(K,g,t),near(K,he,t),near(K,ta,t);d=lambda u,v:round(math.dist(u[1:3],v[1:3])) if u and v else None
        L.append((t,f"    health {a[3]/a[4]:.0%} healer {d(a,b)} yd, tank {d(a,c)} yd, healer's health {b[3]/b[4]:.0%}" if a and b and a[4] and b[4] else '?'));t+=2
    for t,q_,f,ty,d in K['ev']:
        if dt-12<=t<=dt and q_ in(g,he) and ((f=='rotation' and ty in('cast_verified','blow_heal','aftercare')) or ty in('defensive_hit','external_wait','defensive_hold') or (f=='controller' and ty=='order' and d.get('state') in('issued','refused') and d.get('kind') in('guard','place','errand','offering','gate'))):
            L.append((t,('own ' if q_==g else 'HEALER ')+f"{ty} "+' '.join(f'{k}={v}' for k,v in d.items() if k in('kind','what','spell','spell_name','target','state','reason','need','role','why','result','cast'))[:170]))
    for t,s in sorted(L,key=lambda x:x[0]): print(f"{t-dt:6.1f} {s}")
