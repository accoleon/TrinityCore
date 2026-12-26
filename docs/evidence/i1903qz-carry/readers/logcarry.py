"""The four logged carries of the Mystic at the corridor's foot: where it and the party are, every 3 s."""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903qz/readers'))
from lib import *
for L,k,T0 in(('23351536','1615.3',1330.4),('26019547','173.4',1410.5),('26582959','52.4',1394.5),('26968381','346.3',1558.2)):
    r=mc.resolve_ref(L,cache); pl=r.players(); P=r.positions(); print('##',L,k)
    def at(q,s,tol=4):
        p=P.get(q) or []; i=bisect.bisect_left(p,[s]); c=[x for x in p[max(0,i-1):i+1] if abs(x[0]-s)<=tol]
        return min(c,key=lambda x:abs(x[0]-s)) if c else None
    for o in range(-4,70,3):
        c=at(k,T0+o); print(o,c and (round(c[1]),round(c[2])),' '.join(f"{p['spec'].split('-')[-1][:6]}{'*' if p['role']=='tank' else ''}:{(round(z[1]),round(z[2])) if z else None}/{round(math.hypot(c[1]-z[1],c[2]-z[2])) if c and z else None}" for g,p in pl.items() for z in[at(f'{g}.0',T0+o)]))
