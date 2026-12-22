from lib import *
for n in N:
    D=raw(n); s0=D["s0"]; A=D["actors"]; r=run(n)
    D9=[e for e in D["DebuffsF"] if e.get("abilityGameID")==1239860]
    op={}; dur=[]; 
    hits=C.defaultdict(list)
    for h in r["hits"]:
        if h[2]==1239871: hits[(h[1],round(h[0],1))].append(h)
    rows=[]
    for e in D9:
        k=(e["targetID"],e.get("sourceID"),e.get("sourceInstance"))
        t=(e["timestamp"]-s0)/1e3
        if e["type"]=="applydebuff": op[k]=t
        elif e["type"]=="removedebuff" and k in op:
            a=op.pop(k); 
            hh=[h for h in r["hits"] if h[2]==1239871 and a-.05<=h[0]<=t+.1 and h[1][1]==(k[1],k[2] or 0)]
            waves=C.defaultdict(set)
            for h in hh: waves[round(h[0]-a)].add(h[3])
            rows.append((round(t-a,2),[(w,len(s)) for w,s in sorted(waves.items())],all(k[0] in s for s in waves.values())))
    role=C.Counter(r["roles"][e["targetID"]] for e in D9 if e["type"]=="applydebuff")
    print("##",n,role); print("  ",rows)
