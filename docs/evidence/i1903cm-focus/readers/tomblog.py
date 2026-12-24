import sys; sys.argv=["x"]
exec(open("/tmp/cm/tref.py").read().split("for rid")[0])
import collections
A=collections.defaultdict(list)
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,c); p=r.players(); T=collections.defaultdict(list)
    try: ev=r.events("DamageTaken","Friendlies",check=False)
    except Exception as e: print(rid,e); continue
    for e in ev:
        if e.get("abilityGameID")==1241464 and e.get("targetID") in p: T[e["targetID"]].append(r.fs(e["timestamp"]))
    iv=[]
    for a,L in T.items():
        s=b=L[0]
        for t in L[1:]:
            if t-b>2.2: iv.append((s,b,p[a]["role"])); s=t
            b=t
        iv.append((s,b,p[a]["role"]))
    iv.sort(); G=[]
    for x in iv:
        if G and x[0]-G[-1][0][0]<2: G[-1].append(x)
        else: G.append([x])
        A[x[2]].append(x[1]-x[0]+1)
    # what dealers' casts name within 6 s of each tomb cast
    L,C,N=m.ref_aims(r); near=collections.Counter()
    for g in G:
        for t,_,e in C:
            if g[0][0]-1<=t<=g[0][0]+5: near[N[e]]+=1
    print(rid,"casts",len(G),"per cast",[len(g) for g in G],near.most_common(5))
for k,v in A.items(): print(k,len(v),"median",st.median(v),"p90",sorted(v)[int(.9*(len(v)-1))])
