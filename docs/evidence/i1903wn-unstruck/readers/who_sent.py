"""who_sent.py FILE.sqlite KEY SPECID FROM TO: a member's movement and order rows with its health and yards to healer and tank."""
from reach import *
f,k,spec,a,b=sys.argv[1:6];spec,a,b=int(spec),float(a),float(b);K=next(K for K in keys(f) if K['label'].split()[1]==k);M=K['members'];g=next(x for x in M if M[x][1]==spec);tk=tankof(K);he=next(x for x in M if M[x][2]=='healer');P={x:sorted(K['pos'][x]) for x in M};last=None
for t,w,ft,ty,d in K['ev']:
    if a<=t<=b and w==g and ft in('gate','avoid','steer','follow','owner','spacing','lead','way','controller','boon','pull','target','encounter','cooldown') and ty not in('defensive_forecast','posture','posture_from'):
        z=(ft,ty,d.get('kind'),d.get('result'),d.get('owner'),d.get('state'))
        if z==last: continue
        last=z;p=at(P[g],t);print(f"{t:.1f} hp {p[3]/p[4]:.0%} healer {yd(p,at(P[he],t)):.0f} tank {yd(p,at(P[tk],t)):.0f} {ft}/{ty}",str({q:v for q,v in d.items() if q not in('group','instance_id','instance','party','target_guid','map','z') and v not in('',0,None,False)})[:230])
