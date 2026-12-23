import sys,collections as C; sys.path.insert(0,'qg'); import lib
S=lib.load('qz.pkl'); G=lib.groups(S)
def sit(x,i):
    n=len(x.alive[i])
    b=[q for q in lib.BOSS if x.bossat.get((q,i))]
    return b[0] if b else 't1-3' if 0<n<4 else 't4-7' if 0<n<8 else 't8+' if n else None
for x in S.values():
    x.bossat=C.Counter()
    for d in x.s['d']:
        if d[6] in lib.BOSS:
            for k in(-2,-1,0,1,2): x.bossat[d[6],int(d[0])+k]+=1
sp=sys.argv[1]; ids=[int(q) for q in sys.argv[2].split(',')]
for g,ss in G.items():
    n=C.Counter();T=C.Counter()
    for x in ss:
        for i in range(len(x.alive)):
            s=sit(x,i); T[s]+=1
        for t,s in x.s['c'][sp]:
            if s in ids and int(t)<len(x.alive): n[s,sit(x,int(t))]+=1
    print(g,' || '.join(f"{i}: "+' '.join(f"{str(s)}:{n[i,s]*60/T[s]:.1f}" for s in sorted(T,key=str) if s and T[s]>50) for i in ids))
