"""nocast.py KEY...: seconds with a creature in the dealer's reach and no cast (8+ living, 0-20 s after the newest first hit): the last not_cast gate rows and what else it does."""
import sys,pickle,math,collections as C,io,contextlib
KS=sys.argv[1:] or "aa ab ac ad".split(); sys.argv=["x",*KS]
with contextlib.redirect_stdout(io.StringIO()): exec(open("readers/split.py").read())
A=C.defaultdict(C.Counter); G=C.defaultdict(C.Counter); N=C.Counter()
for K in KS:
    d=load(K); ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; real=[u for u in d["units"] if u["real"] and not u["touch"] and u["death"]]
    SP={}; cs=C.defaultdict(set); by=C.defaultdict(list)
    for t,m,x in d["casts"]: cs[m].add(int(t))
    for t,m,f,x,y,p in ev:
        if f=="pull.stand_pack": SP.setdefault(int(t),p)
        by[m,int(t)].append((f,p))
    for s in range(int(d["end"])):
        if any(b[0]<=s<=(b[1] or 0) for b in d["boss"].values()): continue
        L=[u for u in real if u["start"]<=s<u["death"]]
        if len(L)<8 or not 0<=s-max(u["start"] for u in L)<20 or s not in SP: continue
        un=[tuple(map(float,z.split(":")[1:3])) for z in SP[s]["units"].split(";") if z]
        for m in ("Arms","Subtlety","Elemental","Holy"):
            p=at(d["pos"][m],s+.5)
            if not un or s in cs[m] or min(math.hypot(u[0]-p[1],u[1]-p[2]) for u in un)>(40 if m in("Elemental","Holy") else 8): continue
            N[m]+=1
            for f,q in by[m,s]:
                w=q.get("what") or q.get("result") or ""; A[m][f+":"+str(w)]+=1
                if f=="rotation.cast" and q.get("what")=="not_cast": G[m][q.get("gate")]+=1
for m in N: print(m,N[m],"s |",", ".join(f"{k} {v}" for k,v in A[m].most_common(14)),"| gates",dict(G[m].most_common(6)))
