from echo import *
X=[];B=[];D=[];Z=[];rd=collections.defaultdict(list)
q=lambda v:[round(x,1) for x in (min(v),*st.quantiles(v,n=20)[0:1],*st.quantiles(v,n=4),*st.quantiles(v,n=20)[-1:],max(v))]
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f); t0=min(e["timestamp"] for e in ev if e.get("abilityGameID")==1242860)
    cls={a["id"]:a["subType"] for a in d["actors"] if a["type"]=="Player"}
    boss=[(e["timestamp"],W(e)) for e in ev if e.get("x") and e.get("resourceActor")==1 and e["type"]=="cast" and e.get("abilityGameID") in(1242860,1297792,1297797,1243569)]
    for t,p in boss:
        B.append((p[1],-p[0]))
        for a in P:
            r=at(a,t,700)
            if r: X.append((r[1],-r[0])); rd[cls[a]].append(math.dist(r,p))
    for E in echoes.values():
        if E["pos"]: D.append((E["pos"][1],-E["pos"][0]))
for n,v in(("Nalorakk",B),("players",X),("Echo drops",D)): print(n,"world x",q([a for a,_ in v]),"y",q([b for _,b in v]))
for c in((4992,-4850),(5009,-4830),(5010,-4835)):
    print("centre",c,"player distance",q([math.hypot(a-c[0],b-c[1]) for a,b in X]),"drops",q([math.hypot(a-c[0],b-c[1]) for a,b in D]))
for c,v in sorted(rd.items()): print(c,"yd from Nalorakk min/p5/q1/med/q3/p95/max",q(v))
