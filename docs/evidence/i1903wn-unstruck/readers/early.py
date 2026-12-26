"""early.py FILE.sqlite...: the first two gathers, both sides: creatures a member other than the tank damages before the tank does, per gather, by member and spell (the first damage of the pair), how far the tank's
first damage on the creature is behind, and how many such creatures then swing at that member before the tank strikes them. Also the healer: damage to creatures at all, its first heal and its yards to the tank and the pack."""
from unstruck import *
from lows import nm
def row(n,L,own=False):
    S=C.defaultdict(lambda:[0,0,[]]);N=2*len(L);tot=C.Counter();cr=0;multi=C.Counter()
    for K in L:
        hi=end2(K);F,A=first(K);tk=tankof(K);sw,_=unstruck(K);sw={(y[3],y[2]) for y in sw}
        at=C.defaultdict(list)
        for u,by in A.items():
            t0=min(t for t,_ in by.values())
            if not 0<=t0<=hi or not K['unit'][u][0]: continue
            cr+=1
            for g,(t,sp) in by.items():
                if g==tk or t>=F.get(u,9e9): continue
                r=K['members'][g][2];tot[r]+=1;k=(r,sp);S[k][0]+=1;S[k][1]+=(u,g) in sw;S[k][2].append(F.get(u,t+99)-t);at[g].append(t)
        for g,v in at.items():
            v.sort()
            for t in v: multi[(K['members'][g][2],min(5,sum(t-1<=z<=t for z in v)))]+=1
    print(f"== {n}: {len(L)} plays, creatures struck a gather {cr/N:.1f}; damaged by a member before the tank, a gather: healer {tot['healer']/N:.2f}, dealers {tot['dps']/N:.2f}; largest bunch of new ones within 1 s "+', '.join(f'{k[0]} {k[1]}: {v/N:.2f}' for k,v in sorted(multi.items())))
    for r in('healer','dps'):
        for k,v in sorted(((k,v) for k,v in S.items() if k[0]==r),key=lambda x:-x[1][0])[:12]: print(f"     {r} {nm(K,k[1])} {k[1]}: {v[0]/N:.2f} a gather, swung at it {v[1]}, tank behind {q(v[2]):.1f} s p90 {q(v[2],.9):.1f}")
if __name__=='__main__':
    L=[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]
    row('logs +18 and above',L);row('logs with Holy Paladin',[K for K in L if any(m[1]=='Paladin-Holy' for m in K['members'].values())])
    for f in sys.argv[1:]:
        k=[K for K in keys(f) if not(pathlib.Path(f).stem=='wm' and K['label'].split()[1][0] in 'rv')]
        row(pathlib.Path(f).stem,k)
