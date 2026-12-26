"""Own auras whose gains or mean time differ between the log and ours (first 620 s). dur.py ROUTE SPEC"""
from aur import *; DB_=os.environ.get('SH_DB','/tmp/sh/rs.sqlite')
r,spec=sys.argv[1:3]
def st(au):
    o={}
    for i,sp in au.items():
        x=[(a[0],min(a[1],620)) for a in sp if 0<=a[0]<620]
        if x: n=SPELLS.name(i); p=o.get(n,(0,0)); o[n]=(p[0]+len(x),p[1]+sum(b-a for a,b in x))
    return o
L=st(ref_au(r)[spec]); O=[st(our_au(DB_,s)[spec]) for s in load_ours(DB_,r)]
R=[]
for n in L:
    a=L[n]; k=[o.get(n,(0,0)) for o in O]; c=sum(x[0] for x in k)/len(k); t=sum(x[1] for x in k)/len(k)
    if a[0]>=4 and c: 
        ma,mb=a[1]/a[0],t/c; f=max(ma/max(mb,.01),mb/max(ma,.01),a[0]/c,c/a[0]); 
        if f>1.6: R.append((f,n,a[0],ma,c,mb))
    elif a[0]>=4: R.append((9,n,a[0],a[1]/a[0],0,0))
print(r,spec); print('; '.join(f'{n[:30]} {a}x{m:.1f}s/{c:.0f}x{q:.1f}s' for f,n,a,m,c,q in sorted(R,key=lambda x:-x[0])))
