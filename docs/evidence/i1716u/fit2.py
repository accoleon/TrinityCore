import json,collections,statistics as st,math,random
pts=json.load(open('/tmp/i1716u/refpts.json'))
P=[p for p in pts if p[6]>=2 and p[4]>0.05 and abs(p[2]-p[3])<=1]
G=collections.defaultdict(list)
for p in P: G[(p[0],p[1],p[7])].append(p)
G={k:v for k,v in G.items() if len(v)>=3 and len({p[3] for p in v})>=2}
def res(f):
    r=[]
    for v in G.values():
        lr=[math.log(p[4])-math.log(f(p[3])) for p in v]; a=st.median(lr); r+=[x-a for x in lr]
    return r
def score(f): r=res(f); return sum(abs(x) for x in r)/len(r), st.median(abs(x) for x in r), math.sqrt(sum(x*x for x in r)/len(r))
cands=[]
cands.append(('no falloff',None,score(lambda n:1)))
cands.append(('sqrt(5/N) past 5',None,score(lambda n:1 if n<=5 else math.sqrt(5/n))))
cands.append(('5/N past 5 (share of 5 over N)',None,score(lambda n:1 if n<=5 else 5/n)))
best=min(((k,score(lambda n,k=k:1 if n<=5 else k)) for k in [i/100 for i in range(50,101)]),key=lambda x:x[1][0])
cands.append(('flat cut past 5',f'k={best[0]}',best[1]))
best=min(((T,k,score(lambda n,T=T,k=k:1 if n<=T else k)) for T in range(5,15) for k in [i/100 for i in range(50,101)]),key=lambda x:x[2][0])
cands.append(('flat cut past T',f'T={best[0]} k={best[1]}',best[2]))
best=min(((T,score(lambda n,T=T:1 if n<=T else math.sqrt(T/n))) for T in range(5,15)),key=lambda x:x[1][0])
cands.append(('sqrt(T/N) past T',f'T={best[0]}',best[1]))
best=min(((T,score(lambda n,T=T:1 if n<=T else T/n)) for T in range(5,15)),key=lambda x:x[1][0])
cands.append(('T/N past T',f'T={best[0]}',best[1]))
print(f"{'shape':34s} {'params':14s} mean|res| median|res| rms (log units, {sum(len(v) for v in G.values())} points, {len(G)} priest+spell groups)")
for nm,pa,s in cands: print(f"{nm:34s} {pa or '-':14s} {s[0]:.4f}    {s[1]:.4f}     {s[2]:.4f}")
print('T/N past T by T:')
for T in range(5,16): s=score(lambda n,T=T:1 if n<=T else T/n); print(f"  T={T:2d} mean {s[0]:.4f} median {s[1]:.4f}")
print('sqrt(T/N) past T by T:')
for T in range(5,16): s=score(lambda n,T=T:1 if n<=T else math.sqrt(T/n)); print(f"  T={T:2d} mean {s[0]:.4f} median {s[1]:.4f}")
