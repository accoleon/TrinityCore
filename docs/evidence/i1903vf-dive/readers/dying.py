"""dying.py FILE.sqlite...: the orders that call a member that would die back into the healer's reach: state, health and yards to the healer when given and where it ended."""
from dives import *
for f in sys.argv[1:]:
    for K in keys(f):
        he=next(g for g in K['members'] if K['members'][g][2]=='healer');O={}
        for t,g,ft,ty,d in K['ev']:
            if ty=='order' and d.get('kind')=='place' and d.get('need')=='reach' and d.get('dying'): O.setdefault(d['order_id'],[]).append((t,g,d))
        for i,v in O.items():
            t,g,d=v[0];a,b=near(K,g,t),near(K,he,t);z=v[-1];a2,b2=near(K,g,z[0]),near(K,he,z[0]);yd=lambda p,o:round(((p[1]-o[1])**2+(p[2]-o[2])**2)**.5)
            print(K['label'],K['route'],f"{t:.0f} s",K['members'][g][0],SP[K['members'][g][1]],f"{a[3]/a[4]:.0%} at {yd(a,b)} yd, walk {d.get('travel',0):.0f}",'->',z[2]['state'],z[2].get('reason',''),f"after {z[0]-t:.1f} s, {a2[3]/a2[4]:.0%} at {yd(a2,b2)} yd")
