"""The spots of the muster orders (`need` muster) on route blood: yards to the nearest Avatar of Determination sampled within 3 s, by role. muster_spots.py DB..."""
import sys,math,statistics as st,collections as C;from sides import *
for d in sys.argv[1:]:
    R=C.defaultdict(list)
    for S in keys(d,'blood'):
        U={x[2] for x in S['taken'] if x[4]==1241464}
        for t,g,f,ty,p in S['ev']:
            if (f,ty)==('controller','order') and p['kind']=='place' and p.get('need')=='muster' and p['state']=='issued':
                v=[math.dist((p['spot_x'],p['spot_y']),x[1:3]) for u in U for x in S['pos'].get(u,[]) if abs(x[0]-t)<=3]
                if v: R[p['role']].append(min(v))
    for r,v in sorted(R.items()): print(d,r,'orders',len(v),'spot to the Avatar median %.1f yd'%st.median(v),'beyond 12 yd %.0f%%'%(100*sum(x>12 for x in v)/len(v)))
