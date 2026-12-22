import sys,collections
from pathlib import Path; sys.path[:0]=[str(Path(__file__).resolve().parent.parent/'i1903eu'),str(Path(__file__).resolve().parent)]
from replay import *
import sizes as Z
for ver in ("new","r1.15","r1.3","r1.5"):
    P=collections.defaultdict(lambda:[0,0,0,0])
    for f,(tg,body,draw,d1,a,lust) in CASES:
        r=project(ver,tg,body(ver),draw,d1,a,lust,1.0,.67,245e3); ok=r[0] is not None and r[1] is None; n=len(tg)
        b=("8+" if n>=8 else "5-7" if n>=5 else "1-4")+(" S" if any(e==245855 for _,e,_ in tg) else ""); p=P[b]; l=cls(f)=="lost"; p[0]+=ok; p[1]+=ok and l; p[2]+=1; p[3]+=l
    print(ver,{b:f"{v[0]}/{v[2]} allowed, lost {v[1]}/{v[3]}" for b,v in sorted(P.items())})
    for part in Z.UNITS:
        o,t=Z.run(ver,part,245); print("   ",part,t,"s",[(p,n,f) for p,n,k,f,x in o])
