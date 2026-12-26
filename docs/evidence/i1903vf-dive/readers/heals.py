"""heals.py FILE.sqlite...: what the healer does for a member under Razor Dive, both sides: the healer's casts a second while a damage dealer or itself bleeds, how many go to that member,
and the member's health (its share of maximum) by second of the bleed."""
from dives import *
def row(n,L):
    sec=C.defaultdict(list);c=t=m=0
    for K in L:
        he=next(g for g in K['members'] if K['members'][g][2]=='healer')
        nm={m[0]:g for g,m in K['members'].items()}
        cs=[(x[0],x[2],x[3]) for x in K.get('casts',()) if x[1]==he]
        for e in K.get('ev',()):
            if e[1]==he and e[2]=='rotation' and e[3] in('cast_verified','cast_unverified') and e[4].get('spell'): cs.append((e[0],e[4]['spell'],nm.get(e[4].get('target'))))
            elif e[1]==he and e[2]=='rotation' and e[3] in('blow_heal','aftercare') and e[4].get('what')=='cast': cs.append((e[0],e[4]['spell'],nm.get(e[4].get('target'))))
        cs=[x for i,x in enumerate(sorted(cs,key=lambda x:x[0])) if not any(y[1]==x[1] and 0<x[0]-y[0]<1 for y in sorted(cs,key=lambda x:x[0])[max(0,i-6):i])] if 'ev' in K else cs
        for d in trains(K):
            if len(d['t'])<10 or K['members'][d['g']][2]=='tank': continue
            t+=1;c+=sum(d['a']<=x[0]<=d['a']+10 for x in cs);m+=sum(d['a']<=x[0]<=d['a']+10 and x[2]==d['g'] for x in cs)
            for s in range(0,12,2):
                p=near(K,d['g'],d['a']+s)
                if p and p[4]: sec[s].append(p[3]/p[4])
    print(f"{n}: full bleeds {t}, healer casts in ten seconds {c/max(1,t):.1f}, named at the member {m/max(1,t):.1f}; health by second median (p10): "+', '.join(f"{s} s {sorted(v)[len(v)//2]:.0%} ({sorted(v)[len(v)//10]:.0%})" for s,v in sec.items()))
A=[log(r) for r in RUNS if r not in('22759760','27702609')];row('logs +20 to +22',[K for K in A if 20<=K['level']<=22]);row('logs +23 to +25',[K for K in A if K['level']>=23])
for f in sys.argv[1:]: row(pathlib.Path(f).stem,keys(f))
