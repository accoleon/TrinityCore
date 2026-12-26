"""abil table of the seconds outside the own major cooldown at 7+ creatures. out.py DB ROUTE SPEC [KEYS] [MIN]"""
from burstmix import *
db,route,spec=sys.argv[1:4]; keys=sys.argv[4].split(',') if len(sys.argv)>4 and sys.argv[4]!='-' else None; mn=int(sys.argv[5]) if len(sys.argv)>5 else 7
def tab(S):
    sec=0;D=C.Counter();H=C.Counter();K=C.Counter(); zero=0; blk=[]
    for s in S:
        tg=C.defaultdict(set); own=C.Counter()
        for d in s.dmg:
            tg[int(d[0])].add(d[4])
            if d[1]==spec: own[int(d[0])]+=d[3]
        A=[c[0] for c in s.casts if c[1]==spec and c[2]==ANC[spec]]
        N={x for x in struck(s) if len(tg[x]|tg.get(x-1,set())|tg.get(x+1,set()))>=mn and not any(a-1<=x<a+24 for a in A)}
        sec+=len(N); z=[x for x in sorted(N) if own[x]<50e3]; zero+=len(z); blk.append((s.name,z))
        for d in s.dmg:
            if d[1]==spec and d[0]>=0 and int(d[0]) in N: D[SPELLS.name(d[2]) if d[2] else 'Melee']+=d[3]; H[SPELLS.name(d[2]) if d[2] else 'Melee']+=1
        for c in s.casts:
            if c[1]==spec and int(c[0]) in N: K[SPELLS.name(c[2])]+=1
    return sec,D,H,K,zero,blk
a,b_=tab([load_ref(route)]),tab([s for s in load_ours(db,route) if not keys or s.name in keys])
print(f'{route} {spec} out, {mn}+: log {a[0]} s {sum(a[1].values())/a[0]/1e3:.0f}k/s, idle {a[4]/a[0]:.2f}; ours {b_[0]} s {sum(b_[1].values())/b_[0]/1e3:.0f}k/s, idle {b_[4]/b_[0]:.2f}')
f=lambda p,q:p/q if q else 0
for n in sorted(set(a[1])|set(b_[1]),key=lambda n:-abs(a[1][n]/a[0]-b_[1][n]/b_[0]))[:14]: print(f'  {n[:28]:28} k/s {a[1][n]/a[0]/1e3:6.1f}/{b_[1][n]/b_[0]/1e3:<6.1f} hits/s {a[2][n]/a[0]:5.2f}/{b_[2][n]/b_[0]:<5.2f} k a hit {f(a[1][n],a[2][n])/1e3:5.1f}/{f(b_[1][n],b_[2][n])/1e3:<5.1f} casts/min {a[3][n]/a[0]*60:.1f}/{b_[3][n]/b_[0]*60:.1f}')
print('  casts/min',', '.join(f'{n} {a[3][n]/a[0]*60:.1f}/{b_[3][n]/b_[0]*60:.1f}' for n in sorted(set(a[3])|set(b_[3]),key=lambda n:-a[3][n]/a[0]-b_[3][n]/b_[0])[:24]))
print('  idle seconds: log',a[5][0][1],'ours',b_[5])
