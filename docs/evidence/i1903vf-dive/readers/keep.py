"""keep.py: Razor Dive's choice in the logs and in ours: with how many other members in reach free of the bleed a Striker dives its member of the dive before again, and how
often that member was one it could take. Every log, every level; the part of the draw that keeps the member follows from k + (1 - k) / n."""
from dives import *
from math import sqrt
def table(name,L):
    n=same=could=k2=0;ex=0.;away=C.Counter()
    for K in L:
        T=trains(K);he=[g for g in K['members'] if K['members'][g][2]!='tank']
        for d in T:
            if d['prev'] is None: continue
            t=d['a'];s=near(K,d['u'] if isinstance(d['u'],str) else f"u{d['u']}",t-.5) or near(K,d['g'],t)
            alive=lambda g:not any(q==g and x<t<x+90 for x,q in K['dead'])
            bl=lambda g:any(o is not d and o['g']==g and o['t'][0]<t-.1 and o['t'][-1]>t for o in T)
            fr=[]
            for g in he:
                p=near(K,g,t-.5)
                if alive(g) and not bl(g) and p and s and ((p[1]-s[1])**2+(p[2]-s[2])**2)**.5<=52: fr.append(g)
            n+=1;same+=d['prev']==d['g']
            if d['prev'] in fr: could+=1;k2+=d['prev']==d['g'];ex+=1/len(fr);away[len(fr)]+=1
    p=k2/max(1,could);e=ex/max(1,could);k=(p-e)/(1-e) if e<1 else 0;print(f"{name}: dives after the first {n}, the same member {same/max(1,n):.0%} | it was free and in reach {could}: dived again {p:.0%} +- {1.96*sqrt(p*(1-p)/max(1,could)):.0%}, an even draw would give {e:.0%}, so kept by {k:.0%}; free members {dict(sorted(away.items()))}")
A=[log(r) for r in RUNS if r not in('22759760','27702609')]
for a,b in((2,12),(13,19),(20,22),(23,25),(2,25)): table(f'logs +{a} to +{b}',[K for K in A if a<=K['level']<=b])
for f in sys.argv[1:]: table(pathlib.Path(f).stem,keys(f))
