# in a log: each creature's place and distance to the tank after a place's first blow. usage: logpos.py RUN PLACE(1..3) A B STEP
import sys,pickle
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open('casts.pkl','rb'))
run=int(sys.argv[1]); i=int(sys.argv[2]); a,b,s=map(float,sys.argv[3:6]); route='blood' if run==26968381 else f'log-{run}'
L=log(route,refs); r=refs[run]; o=L['b'][i]; k=K[run]; tank=[q for q,p in k['pl'].items() if p[1]=='tank'][0]
tp=[(c[0],c[4],c[5]) for c in k['casts'] if c[1]==tank and c[4] is not None]
units=[(key,u) for key,u in r['U'].items() if u['entry']!=246591 and any(o-6<=e[0]<o+120 for e in u['ev'])]
t=a
while t<=b:
    T=o+t; q=min(tp,key=lambda c:abs(c[0]-T)); out=[]
    for key,u in units:
        e=[v for v in u['ev'] if v[6] is not None and abs(v[0]-T)<=1.2]
        if e:
            v=min(e,key=lambda v:abs(v[0]-T)); out.append(f"{u['name'][:9]} {((v[6]-q[1])**2+(v[7]-q[2])**2)**.5/100:.0f}yd {100*v[2]//max(1,v[3])}%")
    print(f"+{t:.0f} tank {q[1]/100:.0f},{q[2]/100:.0f}({q[0]-T:+.1f}): "+' | '.join(out)); t+=s
