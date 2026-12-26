"""join.py PKL...: first pull only: health of the pack when the big creature joins, then the big one's share of each member's damage from there to the first small death, each member's damage a second, and the big creature's way."""
import pickle,sys,collections as C,math,bisect,statistics as st
from dmg import pulls
agg=C.defaultdict(list)
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb'))
    if not d['cr']: continue
    P=pulls(d)[:-1]
    if not P: continue
    s,e,xs=P[0]; xs=[x for x in xs if x['maxhp'] and sum(x['dmg'].values())>1e6 and x['life']]
    W=[x for x in xs if x['entry']==245146]; T=[x for x in xs if x['name']=='Ruthless Totemcaller']
    if len(xs)!=5 or len(W)!=1: continue
    w=W[0]; o=[x for x in xs if x is not w]
    at=lambda x,t: x['life'][max(0,bisect.bisect_right([q[0] for q in x['life']],t)-1)]
    j=next((s+t/4 for t in range(0,240) if s+t/4>T[0]['first'] and math.dist(at(w,s+t/4)[2:],at(T[0],s+t/4)[2:])<=8),None)
    fd=min(x['end'] for x in o); ld=max(x['end'] for x in o)
    ids={k for k,x in d['cr'].items() if x is w}; al={k for k,x in d['cr'].items() if any(x is y for y in xs)}
    def sh(lo,hi):
        A=C.Counter();B=C.Counter()
        for t,m,n,i,v,tg,_ in d['done']:
            k=tg if tg in al else (tg[0],0)
            if lo<=t<=hi and k in al: A[m]+=v; B[m]+=v*(k in ids)
        return A,B
    A,B=sh(j,fd); A0,B0=sh(s,j); dur=fd-j
    h=lambda t:'/'.join(f"{100*at(x,t)[1]/x['maxhp']:.0f}" for x in [w]+o)
    print(f"{d['name'][-8:]} +{d['level']} pack +{min(x['first'] for x in o)-s:.1f} join +{j-s:.1f} done before {sum(A0.values())/1e6:.0f}M (W/others {h(j)}) | +{fd-s:.0f} first small dead {h(fd)}; last +{ld-s:.0f} W {100*at(w,ld)[1]/w['maxhp']:.0f}% ends +{w['end']-s:.0f} | share W {sum(B.values())/sum(A.values()):.2f} at {sum(A.values())/dur/1e6:.2f}M/s: "+' '.join(f"{m[:4]} {A[m]/dur/1e3:.0f}k {B[m]/A[m]:.2f}" for m,_ in A.most_common(5)))
