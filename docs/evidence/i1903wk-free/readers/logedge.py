"""logedge.py [ours SET...]: at every Glacial Tomb wave of the Avatar: who stands inside The Winter Squall's ring (a Harsh Winter 1309964 tick within 1.5 s) as the Tomb comes, whether healer and prisoner stand on two sides,
how far the healer walks to the prisoners before the landing of the Pulverize that follows, what is cast at prisoners; and each Shaman's Spirit Walk with the second it comes back."""
import sys
from ev import *
from sec import at
from pair import pairs
import math
RUNS_=[(f"log{r}+{RUNS[r][0]}",base.log(r)) for r in RUNS];O=[(d+S['label'],S) for d in sys.argv[1:] for S in base.keys(d)]
sp=lambda S,g:str(S['members'][g][1])
def inside(S,g,t):
    k=S.setdefault('_in',{}).setdefault(g,sorted(r[0] for r in S['taken'] if r[4]==1309964 and r[1]==g));import bisect
    i=bisect.bisect(k,t);return any(abs(x-t)<=1.6 for x in k[max(0,i-1):i+1])
for lab,X in(('LOGS',RUNS_),('OURS',O)):
    if not X: continue
    T=C.Counter();D=C.defaultdict(list);rows=[]
    for name,S in X:
        lo,hi,end=fight(S);h=S['healer'];P={round(w,1):(land,A) for w,ms,b,land,A in pairs(S)}
        for w,ms in waves(S):
            if not lo-2<=w<=hi: continue
            land,A=P.get(round(w,1),(None,None));storm=any(inside(S,g,w+x) for g in S['members'] for x in(0,1,2))
            T['waves']+=1;T['waves in a storm']+=storm;T['waves before a Pulverize']+=land is not None;T['both']+=storm and land is not None
            hp=at(S,h,w)
            for g,(f,l,n,d) in ms.items():
                if g in(h,S['tank']): continue
                T['holds']+=1;ph=at(S,g,w);a,b=inside(S,h,w+.5),inside(S,g,w+.5);T['holds, the two on two sides']+=a!=b;T[f'healer {"in" if a else "out"}, prisoner {"in" if b else "out"}']+=storm
                if hp and ph:
                    D['healer to prisoner as the Tomb comes'].append(math.dist(hp,ph));z=[math.dist(q,ph) for q in(at(S,h,w+x) for x in(1,2,3,4,5)) if q];D['closest in the 5 s after'].append(min(z) if z else 99)
                    if a!=b: D['two sides: healer to prisoner'].append(math.dist(hp,ph));T['two sides: healer walked in within 4 s']+=any(inside(S,h,w+x)==b for x in(1,2,3,4))
                if land:
                    T['holds before a Pulverize']+=1;T['... on two sides']+=a!=b
                    if a!=b: rows.append((name,round(w),sp(S,g),'healer',sp(S,h),'held %.1f'%(l-f),'yd',hp and ph and round(math.dist(hp,ph)),'landing +%.1f'%(land-w)))
    print(lab,len(X),'fights',dict(T));print('  ',{k:(len(v),'median %.1f p90 %.1f'%(st.median(v),sorted(v)[int(.9*len(v))])) for k,v in D.items()});[print('   ',*r) for r in rows[:40]]
print('SPIRIT WALK in the logs: seconds to the Avatar first blow (negative: before), to the next Tomb of its caster')
nh=nr=0
for name,S in RUNS_:
    lo,hi,end=fight(S);W=waves(S);PW={round(w,1):l for w,ms,b,l,A in pairs(S)}
    for g,m in S['members'].items():
        if 'Shaman' not in m[1]: continue
        u=[t for t,c,x,_ in S['casts'] if c==g and x==58875];hs=[(w,ms[g][0],ms[g][1]) for w,ms in W if g in ms and lo-2<=w<=hi]
        r=[(round(f-lo),'ready' if not[t for t in u if f-60<t<f-.1] else 'back in %d'%(60-(f-max(t for t in u if t<f-.1))),'used %.1f s after'%(min(t for t in u if f-.1<=t<=l+2)-f) if [t for t in u if f-.1<=t<=l+2] else '','before Pulverize' if round(w,1) in PW else '') for w,f,l in hs]
        nh+=len(r);nr+=sum(x[1]=='ready' for x in r);print('  ',name,m[1],'uses',[round(t-lo) for t in u],'holds',r)
print('holds of Shamans',nh,'with Spirit Walk ready',nr)
