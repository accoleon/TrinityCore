import sys,math; sys.path[:0]=['/tmp/nw/r']
from st import *
for sp in(1310209,1310088,1306639,269005):
    G=C.defaultdict(list)
    for r,X in D['ref'].items():
        for s,p in X.items():
            w=[x for x in p['d'] if x[1]==sp]
            i=0
            while i<len(w):
                j=i
                while j<len(w) and w[j][0]-w[i][0]<.06: j+=1
                v=w[i:j];n=len({x[4] for x in v})
                G[n]+= [x[9] or x[2] for x in v if not x[3] and not x[6]]; i=j
    b=S.median([y for n in range(1,6) for y in G[n]]) if any(G[n] for n in range(1,6)) else 1
    print(sp,N.get(sp),' '.join(f"{n}:{S.median(v)/b:.2f}({math.sqrt(8/n) if n>8 else 1:.2f})" for n,v in sorted(G.items()) if len(v)>10))
