import sys; sys.path[:0]=['/tmp/nw/r']
from st import *
# median noncrit non-kill hit by the number of creatures a batch strikes; share of batches
BINS=[(1,1),(2,3),(4,5),(6,8),(9,11),(12,14),(15,19),(20,40)]
def bat(srcs):
    R=C.defaultdict(list)
    for p in srcs:
        B=C.defaultdict(list)
        for x in p['d']:
            if x[5] in BOSS: continue
            B[(x[1],bool(x[7]),x[0])].append(x)
        ser=C.defaultdict(list)
        for (a,pt,t),v in sorted(B.items(),key=lambda z:z[0][2]):
            l=ser[(a,pt)]
            if l and t-l[-1][0]<=.06: l[-1][1].extend(v)
            else: l.append([t,list(v)])
        for k,l in ser.items():
            for t,v in l:
                n=len({x[4] for x in v}); R[k].append((n,[x[2] for x in v if not x[3] and not x[6]],len(v),sum(x[2] for x in v)))
    return R
for s in sys.argv[1].split(','):
    ref=bat([X[s] for r,X in D['ref'].items() if s in X]); our=bat([X[s] for X in D['ours'].values()])
    T=C.Counter()
    for k,v in our.items(): T[k]=sum(x[3] for x in v if x[0]>=4)
    print('==',s)
    for k,_ in T.most_common(16):
        o=[]
        for lo,hi in BINS:
            f=lambda R:[y for x in R.get(k,[]) if lo<=x[0]<=hi for y in x[1]]
            a,b=f(ref),f(our); m=sum(1 for x in ref.get(k,[]) if lo<=x[0]<=hi); q=sum(1 for x in our[k] if lo<=x[0]<=hi)
            o.append(f"{lo}-{hi}: {S.median(a)/1000 if a else 0:.1f}/{S.median(b)/1000 if b else 0:.1f}={S.median(b)/S.median(a) if a and b and S.median(a) else 0:.2f} ({m}/{q})")
        print(k,(N.get(k[0]) or '')[:24],' | '.join(o))
