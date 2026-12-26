"""spirit.py FILE.sqlite...: the second gather's Spirit of Hunger: seconds from its begin of combat to its first effigy, its yards to the tank at both, who struck it first (member, spell), the tank's
yards to it at the begin."""
from hunger import *
def dist(a,b): return ((a[1]-b[1])**2+(a[2]-b[2])**2)**.5 if a and b else None
def one(K):
    E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2]
    if not E: return
    e=E[0];tk=next(g for g in K['members'] if K['members'][g][2]=='tank')
    P=K['pos'].get(e[4]) or K['pos'].get(f'u{e[4]}');best=None
    U=K['unit'];S=[u for u,(en,_) in U.items() if en==245855]
    for u in S:
        pu=u if isinstance(u,str) else f'u{u}'
        n=near(K,pu,e[0])
        if n and abs(n[0]-e[0])<4 and P:
            d=dist(n,P[0])
            if best is None or d<best[0]: best=(d,u,pu)
    if not best: return
    u,pu=best[1],best[2]
    f=sorted([(d[0],'hits',d[1],d[4]) for d in K['dealt'] if d[2]==u and d[0]>60]+[(t[0],'struck by it',t[1],t[4]) for t in K['taken'] if t[2]==u and t[0]>60])[:1]
    b=None
    if 'combat' in K:
        c=[x for x in K['combat'] if x[0]==u and x[1]<=e[0]+1 and x[1]>60]
        if c: b=c[-1][1]
    b=b if b is not None else (f[0][0] if f else e[0])
    y=lambda t:dist(near(K,tk,t),near(K,pu,t));T=lambda t:near(K,tk,t)
    walk=dist(T(b),T(e[0]))
    print(f"  {K['label']:>14} effigy {e[0]:.0f} s lived {e[2]-e[0]:.0f} | Spirit's fight began {e[0]-b:.1f} s before it; first blow {f[0][0]-e[0]:.1f} {f[0][1]} {SP.get(K['members'].get(f[0][2],(0,0))[1],K['members'].get(f[0][2],(0,0))[1])} spell {f[0][3]} | Spirit to tank: at begin {y(b) or -1:.0f}, at effigy {y(e[0]) or -1:.0f}, 4 s later {y(e[0]+4) or -1:.0f}, 8 s {y(e[0]+8) or -1:.0f} | tank walked {walk or 0:.0f} yd meanwhile")
    return e[2]-e[0],y(b),y(e[0]),e[0]-b
for n,L in [('logs',[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18])]+[(f,keys(f)) for f in sys.argv[1:]]:
    print(n);R=[r for r in map(one,L) if r];print('  median: lived %.1f, Spirit to tank at begin %.0f, at effigy %.0f, begin to effigy %.1f'%tuple(q([r[i] for r in R if r[i] is not None]) for i in range(4)))
