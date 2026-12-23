# casts a minute at packs lo..hi, standardised to the logs' state mix
from lib import *
want,lo,hi=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]);cells=C.defaultdict(list)
for g,r,X in srcs():
    if r=='27596246' or want not in X: continue
    P=pack(X);K=C.defaultdict(list)
    for t,s in X[want]['c']: K[int(t//5)].append((t,s))
    for w in windows(g,X,want,P):
        if lo<=w['pack']<=hi: w['c']=K.get(w['k'],[]); cells[g,w['h'],w['m']].append(w)
ks=[(h,m) for h in(False,True) for m in(False,True) if len(cells['logs',h,m])>=4 and len(cells['ours',h,m])>=4]
T=sum(len(cells['logs',*k]) for k in ks)
R={}
for g in('logs','ours'):
    c=C.Counter()
    for k in ks:
        f=len(cells['logs',*k])/T/len(cells[g,*k])*12
        for w in cells[g,*k]:
            for t,s in w['c']: c[s]+=f
    R[g]=c
print('==',want,lo,hi)
for s in sorted(set(R['logs'])|set(R['ours']),key=lambda s:-max(R['logs'][s],R['ours'][s])):
    if max(R['logs'][s],R['ours'][s])>=.4: print(f"  {str(N.get(s))[:34]:34} {s:8} {R['logs'][s]:6.1f} {R['ours'][s]:6.1f}  {R['ours'][s]-R['logs'][s]:+.1f}")
