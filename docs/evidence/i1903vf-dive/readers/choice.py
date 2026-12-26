"""choice.py FILE.sqlite...: whom a Striker dives: the rank by distance among the members in reach (no tank) at the dive before the leap, the distance, the spread over the members of one party,
and what the first dive takes; an even draw beside it."""
from dives import *
def row(n,L):
    r=C.Counter();e=C.Counter();ds=[];sp=[];last=0;N=0
    for K in L:
        he=[g for g in K['members'] if K['members'][g][2]!='tank'];cnt=C.Counter()
        for d in trains(K):
            cnt[d['g']]+=1
            s=near(K,d['u'] if isinstance(d['u'],str) else f"u{d['u']}",d['a']-1.2)
            q=sorted((((p[1]-s[1])**2+(p[2]-s[2])**2)**.5,g) for g in he if s and (p:=near(K,g,d['a']-1.2)))
            q=[x for x in q if x[0]<=52]
            if len(q)>1 and d['g'] in [g for _,g in q]:
                i=[g for _,g in q].index(d['g']);N+=1;r['nearest']+=i==0;r['farthest']+=i==len(q)-1;e['nearest']+=1/len(q);e['farthest']+=1/len(q);ds.append(q[i][0])
        if cnt: sp.append(max(cnt.values())/sum(cnt.values()))
    ds.sort();print(f"{n}: dives placed {N}, at the nearest {r['nearest']/N:.0%} (even draw {e['nearest']/N:.0%}), at the farthest {r['farthest']/N:.0%} ({e['farthest']/N:.0%}); leap median {ds[len(ds)//2]:.0f} yd, p90 {ds[int(.9*len(ds))]:.0f}, longest {ds[-1]:.0f}; the most dived member takes {sorted(sp)[len(sp)//2]:.0%} of a party's dives (median)")
A=[log(r) for r in RUNS if r not in('22759760','27702609')];row('logs, all levels',A);row('logs +20 to +25',[K for K in A if K['level']>=20])
for f in sys.argv[1:]: row(pathlib.Path(f).stem,keys(f))
