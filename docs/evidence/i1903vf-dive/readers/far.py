"""far.py FILE.sqlite LABEL FROM TO NAME-PREFIX: a member's way, health and yards to healer and tank each second, its order and way rows."""
from dives import *
K=next(K for K in keys(sys.argv[1]) if K['label'].endswith(sys.argv[2]));a,b=float(sys.argv[3]),float(sys.argv[4])
g=next(g for g in K['members'] if K['members'][g][0].startswith(sys.argv[5]));h=next(q for q in K['members'] if K['members'][q][2]=='healer');ta=next(q for q in K['members'] if K['members'][q][2]=='tank')
yd=lambda p,o:round(((p[1]-o[1])**2+(p[2]-o[2])**2)**.5) if p and o else None
for t in range(int(a),int(b)): p=near(K,g,t);print(t,f"{p[3]/p[4]:.0%}",(round(p[1]),round(p[2])),'healer',yd(p,near(K,h,t)),'tank',yd(p,near(K,ta,t)),end=' | ')
print();last=None
for t,q,f,ty,d in K['ev']:
    if q==g and a<=t<=b and f in('way','pull','controller','follow','owner','spacing','errand','target','recovery','chain') and ty not in('defensive_forecast','posture','assist','reach'):
        k=(f,ty,str(d.get('kind')),d.get('state'),d.get('caller'))
        if k!=last: print(f'{t:.1f} {f}.{ty}',json.dumps({k:v for k,v in d.items() if v not in(None,'',0,False,[],{})})[:210])
        last=k
