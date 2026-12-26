from track import *
import collections
r=ref(sys.argv[1]); lo,hi=float(sys.argv[2]),float(sys.argv[3])
act,sp=r.master(); pl=r.players(); tr=m.cor.tracks(r)
if len(sys.argv)>4 and sys.argv[4]=='src': print(inspect.getsource(m.cor.tracks))
for p,s in tr.items():
    print('==',pl[p]['spec'], len(s))
    s=[q for q in s if lo<=q[0]<=hi]
    last=None; out=[]
    for q in s:
        t,x,y=q[:3]
        if last is None or t-last[0]>=2.0:
            near=min((math.hypot(x-a,y-b),n) for n,(a,b) in O.items())
            gap='' if last is None or t-last[0]<4 else f" GAP{t-last[0]:.0f}"
            out.append(f"{gap} {t:.0f}:({x:.0f},{y:.0f}){near[1]+' '+str(round(near[0])) if near[0]<20 else ''}"); last=(t,x,y)
    print(' '.join(out))
print('== offcombat casts')
