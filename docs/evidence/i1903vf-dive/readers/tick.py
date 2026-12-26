"""tick.py FILE.sqlite...: one tick of the bleed at +21 by specialization, thousands: before reductions, after them, the member's maximum health."""
from dives import *
W={'Paladin-Holy':'Holy','Warrior-Arms':'Arms','Shaman-Elemental':'Elemental','Rogue-Subtlety':'Subtlety'}
def row(n,L):
    v=C.defaultdict(list)
    for K in L:
        for x in K['taken']:
            if x[4]==BLEED and x[7]: sp=K['members'][x[1]][1];v[SP.get(sp,W.get(sp))].append((x[7],x[5]+x[6],x[9]))
    m=lambda q:sorted(q)[len(q)//2]/1000
    print(n+': '+'; '.join(f"{s} {m([a for a,_,_ in q]):.0f} (largest {max(a for a,_,_ in q)/1000:.0f}) -> {m([b for _,b,_ in q]):.0f} of {m([c for _,_,c in q if c]):.0f}" for s,q in sorted(v.items(),key=str) if s))
A=[log(r) for r in RUNS if r not in('22759760','27702609')]
for l in(20,21): row(f'logs +{l}',[K for K in A if K['level']==l])
for f in sys.argv[1:]: row(pathlib.Path(f).stem+' +21',keys(f))
