"""join.py S.pkl: waves of 8+ alive >=15 s: per dealer the second he joins (first 3 s in which he strikes half of the alive ones), k/s by seconds after the join, and the wave seconds before the join; majors start after the join."""
import sys, statistics as st, collections as C; sys.path.insert(0,'qg'); import lib
S=lib.load(sys.argv[1]); G=lib.groups(S); M={"Subtlety":(121471,185313,280719),"Arms":(107574,446035,167105),"Elemental":(114050,462620,191634)}
PH=[(0,5),(5,10),(10,15),(15,20),(20,30),(30,45),(45,120)]
for g,ss in G.items():
    for sp in ("Blood",)+lib.DEALERS:
        J=[];P=C.Counter();N=C.Counter();A=C.Counter();pre=0;never=0;prea=0;w=0;MJ=C.defaultdict(list)
        for x in ss:
            for a,b in lib.spans([i for i in x.trash if len(x.alive[i])>=8],6):
                if b-a<12: continue
                w+=1; j=None
                for i in range(int(a),int(b)+1):
                    h=set().union(*[x.hit[sp][q] for q in range(i,i+3)])
                    if len(h)*2>=len(x.alive[i])>0: j=i; break
                if j is None: never+=1; pre+=b-a; continue
                J.append(j-a); pre+=j-a
                for i in range(j,int(b)+1):
                    p=next((q for q in PH if q[0]<=i-j<q[1]),None)
                    if p: P[p]+=x.dmg[sp][i]; N[p]+=1; A[p]+=len(x.alive[i])
                for m in M.get(sp,()):
                    t=[q for q,s in x.s["c"][sp] if s==m and j-6<=q<=b]
                    MJ[m].append(t[0]-j if t else None)
        n=len(ss); print(f"{g:8} {sp:9} waves a key {w/n:4.1f} never {never/n:.1f} | joins after median {st.median(J):.0f} mean {st.mean(J):.1f}, s before join a key {pre/n:.0f} | "+" ".join(f"{p[0]}-{p[1]}:{P[p]/max(1,N[p])/1e3:.0f}({N[p]/n:.0f}s,{A[p]/max(1,N[p]):.0f})" for p in PH)+" | "+" ".join(f"{m}: {sum(v is not None for v in V)/len(V):.2f} med {st.median([v for v in V if v is not None] or [0]):.0f}" for m,V in MJ.items()))
