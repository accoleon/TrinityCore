"""arr.py PKL..: when the first Spirit is first struck, stands within 8 yd (centre) of the tank for good (3 s), and each dealer first strikes it"""
import sys; sys.path.insert(0,'rd')
from common import *
from sec import pos,near
for f in sys.argv[1:]:
    D=pickle.load(open(f,'rb')); D={'ref':D} if 'done' in D else D
    for n,P in D.items():
        k=next((x[5] for x in sorted(P['done'],key=lambda x:x[0]) if x[4]==SPIRIT and x[0]>-15),None); T=pos(P)['tank'] if P.get('pos') else []
        S=[(t,float(u[1]),float(u[2])) for t,d,U in P.get('pack',[]) for u in U if u[0]==str(SPIRIT)]
        w=None; run=0
        for i in range(-20,40):
            p,q=near(T,i),near(S,i)
            ok=p and q and ((p[1]-q[1])**2+(p[2]-q[2])**2)**.5<=8
            run=run+1 if ok else 0
            if run==3: w=i-2; break
        fs={m:min([round(x[0],1) for x in P['done'] if x[5]==k and x[1]==m and x[3]>30000] or [None]) for m in ORDER if m!='healer'}
        prov=[(round(x[0],1)) for x in P['casts'] if x[1]=='tank' and x[2] in(115546,) and -20<x[0]<30]
        print(n,'first struck',min(v for v in fs.values() if v is not None),'by the tank for good',w,fs,'Provoke',prov)
