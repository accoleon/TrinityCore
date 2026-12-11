import json,collections,statistics as st,math,sys
pts=json.load(open('/tmp/i1716u/refpts.json'))
spells=set(map(int,sys.argv[1].split(','))) if len(sys.argv)>1 else None
P=[p for p in pts if (p[6]>=2) and p[4]>0.05 and abs(p[2]-p[3])<=1 and (spells is None or p[7] in spells)]
G=collections.defaultdict(list)
for p in P: G[(p[0],p[1],p[7])].append(p)
G={k:v for k,v in G.items() if len(v)>=3 and len({p[3] for p in v})>=2}
print('points',sum(len(v) for v in G.values()),'groups',len(G))
cap=lambda n: min(n,16)
h=collections.defaultdict(float)
for it in range(50):
    a={g:st.median(math.log(p[4])-h[cap(p[3])] for p in v) for g,v in G.items()}
    byn=collections.defaultdict(list)
    for g,v in G.items():
        for p in v: byn[cap(p[3])].append(math.log(p[4])-a[g])
    h=collections.defaultdict(float,{n:st.median(x) for n,x in byn.items()})
    base=st.median([x for n in byn if n<=5 for x in byn[n]]) if any(n<=5 for n in byn) else 0
    h=collections.defaultdict(float,{n:x-base for n,x in h.items()})
print('N n  factor(nonparametric)')
for n in sorted(byn): print(f"{n:2d} {len(byn[n]):4d} {math.exp(h[n]):.3f}")
json.dump({str(n):[math.exp(h[n]),len(byn[n])] for n in byn},open('/tmp/i1716u/nonpar.json','w'))
# parametric fits with group offsets
shapes={'none':lambda n,k:1.0,'flat cut past 5':lambda n,k:1.0 if n<=5 else k,'sqrt(5/N)':lambda n,k:1.0 if n<=5 else math.sqrt(5/n),
 '5/N':lambda n,k:1.0 if n<=5 else 5/n,'(5/N)^p':lambda n,k:1.0 if n<=5 else (5/n)**k}
grid=[i/100 for i in range(1,151)]
def res(f,k):
    r=[]
    for v in G.values():
        lr=[math.log(p[4])-math.log(f(p[3],k)) for p in v]; a=st.median(lr); r+=[x-a for x in lr]
    return r
for nm,f in shapes.items():
    k=min(grid,key=lambda k:sum(abs(x) for x in res(f,k))) if nm in('flat cut past 5','(5/N)^p') else 0
    r=res(f,k); print(f"{nm:16s} k={k:.2f} mean|res| {sum(abs(x) for x in r)/len(r):.4f} median|res| {st.median(abs(x) for x in r):.4f}")
