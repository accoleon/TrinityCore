import sys
from ev import *
from sec import at
from pulv import av
import math
NAME={1296519:'Ward',1241464:'Tomb',1239871:'Cryo',1240280:'PULV',1309964:'HWinter',1252825:'HWinds',0:'melee',1265400:'Frostb'}
SETS=[(d,S) for d in (sys.argv[1:] or('ul','uj','uq')) for S in base.keys(d)]
for d,S in SETS:
    try: lo,hi,end=fight(S)
    except Exception as e: continue
    A=av(S)
    for t,g in S['dead']:
        if not lo-5<=t<=end+3: continue
        r=[x for x in S['taken'] if x[1]==g and t-9<=x[0]<=t+.1]
        P=lambda u,x:at(S,u,x)
        ds=lambda u,x:round(math.dist(P(g,x),P(u,x))) if P(g,x) and P(u,x) else None
        print(d,S['label'],round(t,1),'+%d'%(t-lo),S['members'][g][1:],'| tank,healer,avatar yd',ds(S['tank'],t-.5),ds(S['healer'],t-.5),ds(A,t-.5),'| tomb cast',[round(x-t,1) for x in casts(S,1241463) if t-12<x<t],'pulv cast',[round(x-t,1) for x in casts(S,1240280) if t-12<x<t],'creatures striking',len({x[2] for x in r}))
        print('    ',' '.join(f"{x[0]-t:.1f}:{NAME.get(x[4],x[4])}{round((x[5]+(x[6] or 0))/1e3)}" for x in r))
