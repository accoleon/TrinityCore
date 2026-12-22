from lib import *
for ent,sp,cast in ((244889,1290205,2.5),(244759,1235829,4),(245139,1246687,2.5),(241814,1241214,2.5)):
    rows=[]
    for n in N:
        D=raw(n) ; s0=D["s0"]; A=D["actors"]
        r=run(n)
        KI=[((e["timestamp"]-s0)/1e3,(A.get(e.get("targetID")) or {}).get("gameID"),(e.get("targetID"),e.get("targetInstance") or 0),e.get("abilityGameID")) for e in D["InterruptsF"]]
        for u in r["units"]:
            if u[0]!=ent: continue
            B=[(b[0],b[2]) for b in r["begins"] if b[1]==u]
            for (a,s),(b,s2) in zip(B,B[1:]):
                if s!=sp or s2!=sp: continue
                k=[x for x in KI if x[2]==u[1] and a<=x[0]<=a+cast+.1]
                if k: rows.append((b-a,k[0][0]-a,b-k[0][0],k[0][3]))
    rows.sort(key=lambda z:z[1])
    print(ent,len(rows)); print("  gap hist",sorted(C.Counter(round((r[0])/1.2145,1) for r in rows).items()))
    by=C.defaultdict(list)
    for r in rows: by[r[3]].append(r[2])
    for k,v in by.items(): v.sort(); print("   kick",k,len(v),"after kick min",round(v[0],2),"p10",round(v[len(v)//10],2),"med",round(S.median(v),2),"p90",round(v[len(v)*9//10],2))
    a=[r[2] for r in rows]; g=[r[0] for r in rows]
    print("   first third kicks gap",S.median(g[:len(g)//3]),"last third",S.median(g[-len(g)//3:]),"after",S.median(a[:len(a)//3]),S.median(a[-len(a)//3:]))
