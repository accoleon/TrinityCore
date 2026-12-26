"""Critical strike share of a spell's hits, by an own aura up or not. crit.py ROUTE SPEC SPELL|- [LOBIN HIBIN]"""
from aur import *; DB_=os.environ.get('SH_DB','/tmp/sh/rs.sqlite')
r,spec,sp=sys.argv[1:4]; lo,hi=(int(sys.argv[4]),int(sys.argv[5])) if len(sys.argv)>4 else (0,4)
def rows(P):
    n=[0,0]; u=C.defaultdict(lambda:[0,0]); tm=C.defaultdict(lambda:[0,0])
    for s,au in P:
        N=struck(s); A={SPELLS.name(i):[(x[0],x[1]) for x in x_] for i,x_ in au.items()}
        for d in s.dmg:
            if d[1]!=spec or not 0<=d[0]<620 or len(d)<7: continue
            if sp!='-' and SPELLS.name(d[2] or 0)!=sp: continue
            k=N.get(int(d[0])); 
            if k is None or not lo<=k<=hi: continue
            c=bool(d[6]); n[0]+=1; n[1]+=c; tm[int(d[0]//40)*40][0]+=1; tm[int(d[0]//40)*40][1]+=c
            for a,x in A.items():
                if any(p<=d[0]<=q for p,q in x): u[a][0]+=1; u[a][1]+=c
    return n,u,tm
a=rows([(load_ref(r),ref_au(r)[spec])]); o=load_ours(DB_,r); b_=rows([(x,our_au(DB_,x)[spec]) for x in o])
print(r,spec,sp,f'log {a[0]} {a[0][1]/a[0][0]:.2f} ours {b_[0]} {b_[0][1]/b_[0][0]:.2f}')
print(' by 40 s',' '.join(f'{t}:{a[2][t][1]/max(1,a[2][t][0]):.2f}/{b_[2][t][1]/max(1,b_[2][t][0]):.2f}' for t in sorted(a[2])))
q=lambda v,n:(v[1]/v[0] if v[0] else 0,(n[1]-v[1])/(n[0]-v[0]) if n[0]>v[0] else 0)
R=[]
for k in set(a[1])|set(b_[1]):
    v,w=a[1][k],b_[1][k]
    if .1<v[0]/a[0][0]<.92: x=q(v,a[0]); R.append((abs(x[0]-x[1]),k,v[0]/a[0][0],x,w[0]/b_[0][0],q(w,b_[0])))
for d,k,s1,x,s2,y in sorted(R,reverse=True)[:14]: print(f'  {k[:34]:34} log up {s1:.2f}: crit {x[0]:.2f} up, {x[1]:.2f} not | ours up {s2:.2f}: {y[0]:.2f}, {y[1]:.2f}')
