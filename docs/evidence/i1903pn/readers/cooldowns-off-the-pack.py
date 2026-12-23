# major cooldowns and pack-bound casts at packs of 8 and more: creatures struck by the next area hits against the pack
from lib import *
Q={'Rogue-Subtlety':({121471:'Shadow Blades',185313:'Shadow Dance',280719:'Secret Technique'},(319175,197835,280720)),'Warrior-Arms':({107574:'Avatar',446035:'Bladestorm',167105:'Colossus Smash'},(845,50622,446005)),'Shaman-Elemental':({114050:'Ascendance',462620:'Earthquake'},(77478,))}
for s,(cds,ids) in Q.items():
    for c,nm in cds.items():
        for g0 in('logs','ours'):
            n=low=0;loss=0
            for g,r,X in srcs():
                if g!=g0 or s not in X or r=='27596246': continue
                P=pack(X);last=-9;d=X[s]['d'];T=[x[0] for x in d]
                for t,k in X[s]['c']:
                    if k!=c or t-last<1.9*(c in(191634,)) +.6: continue
                    last=t; pk=len(P.get(int(t//5),()))
                    v=[x for x in d[bisect.bisect_left(T,t):bisect.bisect_left(T,t+4)] if x[1] in ids]
                    if pk<10 or any(x[5] in BOSS for x in v): continue
                    b=C.defaultdict(set)
                    for x in v: b[(x[1],round(x[0]*10))].add(x[4])
                    m=max((len(q) for q in b.values()),default=0) if c!=462620 else (len(next(iter(b.values()))) if b else 0)
                    n+=1; low+= m*2<pk
            print(f'{s:18}{nm:18}{g0}: casts {n}, struck under half of the pack {low} ({100*low/max(1,n):.0f}%)')
