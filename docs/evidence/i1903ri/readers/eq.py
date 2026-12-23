"""eq.py S.pkl SPEC: per situation (trash by creatures alive, each boss), spec's k/s by spell ours against the two logs, weighted on OUR seconds per bin: loss M a key; hits/min, dmg per plain hit, crit; casts/min of each spell."""
import sys, statistics as st, collections as C; sys.path.insert(0,'qg'); import lib
S = lib.load(sys.argv[1]); G = lib.groups(S); sp = sys.argv[2]; NM = S["26968381"].s["names"]; top=int(sys.argv[3]) if len(sys.argv)>3 else 16
B = [("t1-3",1,3),("t4-7",4,7),("t8+",8,99)]
bn = {241812:"HM",244100:"SW",246404:"NA"}
def bins(x):
    o={}
    for i in x.trash:
        a=max(1,len(x.alive[i])); o[i]=next(b for b,p,q in B if p<=a<=q)
    seen=set()
    for (b,(p,q)) in [( None,z) for z in x.boss]:
        # which boss
        for e in lib.BOSS:
            if any(d[6]==e and p<=d[0]<=q for d in x.s["d"][:0]): pass
    bt=C.defaultdict(list)
    for d in x.s["d"]:
        if d[6] in bn: bt[d[6]].append(d[0])
    for e,v in bt.items():
        for p,q in lib.pulls({"d":[(t,0,0,0,0,0,e) for t in v]})[:1]:
            for i in range(int(p),int(q)+1): o[i]=bn[e]
    return o
def alive(x,sp,i): return not any(s==sp and u<=i<v for s,u,v in x.s["dead"])
R={}
for g,ss in G.items():
    sec=C.Counter(); dead=C.Counter(); D=C.defaultdict(C.Counter); H=C.defaultdict(C.Counter); N=C.defaultdict(lambda:C.defaultdict(list)); K=C.defaultdict(C.Counter); CS=C.defaultdict(C.Counter); onb=C.Counter()
    for x in ss:
        o=bins(x)
        for i,b in o.items():
            if alive(x,sp,i): sec[b]+=1
            else: dead[b]+=1
        for d in x.s["d"]:
            if d[1]!=sp or int(d[0]) not in o: continue
            b=o[int(d[0])]; k=(d[2],1 if d[8] else 0); D[b][k]+=d[3]; H[b][k]+=1; K[b][k]+=d[4]
            if d[6] in bn: onb[b]+=d[3]
            if not d[4] and not d[7]: N[b][k].append(d[3])
        for t,s in x.s["c"][sp]:
            if int(t) in o: CS[b if 0 else o[int(t)]][s]+=1
    R[g]=(sec,dead,D,H,N,K,CS,len(ss),onb)
for b in ("t1-3","t4-7","t8+","HM","SW","NA"):
    print(f"\n### {sp} {b}: "+" | ".join(f"{g} {R[g][0][b]/R[g][7]:.0f}s dead {R[g][1][b]/R[g][7]:.0f} {sum(R[g][2][b].values())/max(1,R[g][0][b])/1e3:.0f}k/s (boss {R[g][8][b]/max(1,R[g][0][b])/1e3:.0f})" for g in R))
    ks=C.Counter()
    for g in R:
        for k,v in R[g][2][b].items(): ks[k]=max(ks[k],v/max(1,R[g][0][b]))
    for k,_ in ks.most_common(top):
        c=[]
        for g in R:
            sec,dead,D,H,N,K,CS,n,_o=R[g]; s=max(1,sec[b]); h=H[b][k]
            c.append(f"{D[b][k]/s/1e3:4.0f} {60*h/s:5.0f} {st.median(N[b][k])/1e3 if N[b][k] else 0:5.0f} {100*K[b][k]/max(1,h):3.0f}%")
        print(f"{k[0]:8}{'p' if k[1] else ' '} {str(NM.get(k[0]))[:20]:20} | "+" | ".join(c))
    cs=C.Counter()
    for g in ("log +24","log +21","qz +24"):
        for k,v in R[g][6][b].items(): cs[k]=max(cs[k],60*v/max(1,R[g][0][b]))
    print("  casts/min: "+"; ".join(f"{NM.get(k,k)} {k} "+"/".join(f"{60*R[g][6][b][k]/max(1,R[g][0][b]):.1f}" for g in R) for k,v in cs.most_common(26) if v>=.6))
