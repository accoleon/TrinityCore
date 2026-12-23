"""boss.py S.pkl SPEC: hits on the boss itself, three bosses pooled (first pull each, member alive): k/s, hits/min, plain median, crit; seconds; also share of hits below"""
import sys, statistics as st, collections as C; sys.path.insert(0,'qg'); import lib
S=lib.load(sys.argv[1]); sp=sys.argv[2]; G=lib.groups(S); NM=S["26968381"].s["names"]; R={}
for g,ss in G.items():
    sec=0; D=C.Counter();H=C.Counter();K=C.Counter();N=C.defaultdict(list)
    for x in ss:
        for e in lib.BOSS:
            t=[d[0] for d in x.s["d"] if d[6]==e]
            if not t: continue
            p,q=lib.pulls({"d":[(v,0,0,0,0,0,e) for v in t]})[0]; sec+=sum(1 for i in range(int(p),int(q)+1) if not any(s==sp and u<=i<v for s,u,v in x.s["dead"]))
            for d in x.s["d"]:
                if d[1]==sp and d[6]==e and p<=d[0]<=q:
                    k=(d[2],bool(d[8])); D[k]+=d[3];H[k]+=1;K[k]+=d[4]
                    if not d[4]: N[k].append(d[3])
    R[g]=(sec,D,H,K,N)
print(sp,"boss only"," | ".join(f"{g} {R[g][0]}s {sum(R[g][1].values())/R[g][0]/1e3:.0f}k/s" for g in R))
ks=C.Counter()
for g in R:
    for k,v in R[g][1].items(): ks[k]=max(ks[k],v/R[g][0])
for k,_ in ks.most_common(26):
    print(f"{k[0]:8}{'p' if k[1] else ' '} {str(NM.get(k[0]))[:24]:24} | "+" | ".join(f"{D[k]/s/1e3:5.1f} {60*H[k]/s:5.1f} {st.median(N[k])/1e3 if N[k] else 0:5.1f} {100*K[k]/max(1,H[k]):3.0f}%" for s,D,H,K,N in R.values()))
