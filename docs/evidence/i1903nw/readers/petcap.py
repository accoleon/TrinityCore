import sys,math; sys.path[:0]=['/tmp/nw/r']
from st import *
def f(src,sp,pet):
    G=C.defaultdict(list)
    for p in src:
        w=[x for x in p['d'] if x[1]==sp and bool(x[7])==pet]
        i=0
        while i<len(w):
            j=i
            while j<len(w) and w[j][0]-w[i][0]<.06: j+=1
            v=w[i:j];n=len({x[4] for x in v})
            G[n]+= [x[2] for x in v if not x[3] and not x[6]]; i=j
    b=[y for n in range(1,6) for y in G[n]]
    if len(b)<10: return ''
    b=S.median(b); return f'base {b:.0f} '+' '.join(f"{lo}-{hi}:{S.median(v)/b:.2f}({len(v)})" for lo,hi in((6,8),(9,11),(12,14),(15,17),(18,20),(21,30)) for v in [[y for n in range(lo,hi+1) for y in G[n]]] if len(v)>10)
R=[p for X in D['ref'].values() for p in X.values()];O=[p for X in D['ours'].values() for p in X.values()]
ks=C.Counter()
for p in O:
    for x in p['d']:
        if x[7]: ks[x[1]]+=x[2]
for sp,_ in ks.most_common(14): 
    a,b=f(R,sp,True),f(O,sp,True)
    print(sp,N.get(sp),'\n   log ',a,'\n   ours',b)
for sp in(50842,434246,415091,432616,447258,81297,433808,319175,206930,433895):
    print('own',sp,N.get(sp),'\n   log ',f(R,sp,False),'\n   ours',f(O,sp,False))
