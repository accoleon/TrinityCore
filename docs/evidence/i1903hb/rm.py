"""references: the members' closing on the stand. The stand: the tank's mean place over the 5 s from its arrival (first second after which it stays within 8 yd for 5 s). Per second from the first hit: tank's distance to the stand, each member's distance to it, and who is within 12 yd before the tank."""
import sys; sys.path.insert(0,'/tmp/gy'); from rl import *
for x in ['26582959','27596246','27681167','27700909','22980036','22537757']:
    r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x);pos=r.positions();o=r.fs(t0)
    def at(p,t):
        v=[a for a in pos.get(f'{p}.0',[]) if abs(a[0]-o-t)<=1.5]
        if not v: return None
        a=min(v,key=lambda a:abs(a[0]-o-t));return (a[2],-a[1])
    arr=None
    for s in range(6,40):
        c=[at(tk,s+i) for i in range(6)]
        if all(c) and all(math.dist(c[0],z)<8 for z in c): arr=s;st=(sum(z[0] for z in c)/6,sum(z[1] for z in c)/6);break
    if arr is None: print(x,'no stand');continue
    print('==',x,RUNS[x],pl[tk]['spec'],'stand (%.0f,%.0f) tank there at %d'%(*st,arr))
    for p,i in pl.items():
        L=[(s,at(p,s)) for s in range(-4,arr+8)]
        L=[(s,math.dist(z,st)) for s,z in L if z]
        first=next((s for s,d in L if d<=12),None)
        tkd=dict((s,math.dist(z,st)) for s,z in ((s,at(tk,s)) for s in range(-4,arr+8)) if z)
        print('  %-20s'%i['spec'],'within 12 yd at',first,'tank then %.0f yd off'%tkd[first] if first in tkd else '-',' '.join('%d:%.0f'%(s,d) for s,d in L[::2]))
