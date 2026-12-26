"""before.py GLOB [seconds]: around the first death at the stairs: per 1 s who stood where relative to the tank and totems, hp, orders."""
import pickle,glob,sys,collections as C,math
f=sys.argv[1]; d=pickle.load(open(f,'rb')); lo,hi=float(sys.argv[2]),float(sys.argv[3])
cr=[x for x in d['cr'].values() if x['entry'] in (245143,245139,245146,245189,245190,245144,245145,245147)]
t0=min(x['first'] for x in d['cr'].values() if x['entry'] in(245143,245146)); start=d['start']
names={k:v for k,v in d['mem'].items()}
S=['Blood','Holy','Arms','Subtlety','Elemental']
hp={}
def at(sp,t):
    v=[q for q in d['pos'][sp] if q[0]<=t]; return v[-1] if v else None
prev=None
for i in range(int(lo),int(hi)+1):
    t=t0+i; tk=at('Blood',t); out=[]
    for sp in S:
        q=at(sp,t); r=[z for z in d['taken'] if z[1]==sp and t-1<z[0]<=t]
        c=C.Counter()
        for z in r: c[{1246957:'Echo',1246825:'Magma',1247030:'VOLLEY',1246847:'Shoot',1246687:'LB',1297778:'Arc'}.get(z[3],'mel')]+=z[4]+z[5]
        out.append(f"{sp[:4]} {100*q[3]//max(1,q[4]):3.0f}% {math.dist(q[1:3],tk[1:3]):3.0f}y "+','.join(f"{k}{v//1000}" for k,v in c.items()))
    print(f"+{i:3d} "+' | '.join(f"{o:32s}" for o in out))
print('casts/orders')
for r in d['rows']:
    if t0+lo<=r[0]<=t0+hi and r[2] in ('rotation','controller','timeline','movement','position','hazard'):
        if r[3] in ('defensive_order','external_cast','external_wait','cast_landed','defensive_hold','strike','hazard_step','stop') : pass
print(C.Counter((r[2],r[3]) for r in d['rows'] if t0+lo<=r[0]<=t0+hi).most_common(40))
print(C.Counter((r[1],r[2]) for r in d['inst_rows'] if t0+lo<=r[0]<=t0+hi).most_common(30))
