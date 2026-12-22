from lib import *
# begins of a spell a unit; each begin's outcome: completed / kicked / other; gap to the next begin of ANY spell of unit and the same spell
for ent,sp in ((244889,1290205),(244759,1235829),(245139,1246687),(241814,1241214)):
    allg=C.defaultdict(list); first=[]
    for n in N:
        r=run(n)
        for u in r["units"]:
            if u[0]!=ent: continue
            u0=r["units"][u][1]
            B=[(b[0],b[2]) for b in r["begins"] if b[1]==u]; Cc=[(c[0],c[2]) for c in r["casts"] if c[1]==u and c[2]!=1]; K=[k[0] for k in r["kicks"] if k[1]==u]
            seq=sorted([(t,"B",s) for t,s in B]+[(t,"C",s) for t,s in Cc]+[(t,"K",0) for t in K])
            if ent in (244889,244759) : print(n,u,"died",r["units"][u][3] and round(r["units"][u][3]-u0,1)," ".join(f"{t-u0:.1f}{w}{str(s)[-3:]}" for t,w,s in seq)[:900])
            bs=[t for t,s in B if s==sp]
            if bs: first.append(bs[0]-u0)
            for a,b in zip(bs,bs[1:]):
                k=[x for x in K if a<=x<=a+2.6]; c=[x for x,s in Cc if s==sp and a<x<=a+4.2]
                oth=any(s!=sp and a<t<b for t,s in B)
                allg[("kick" if k else "done" if c else "stop",oth)].append((b-a,(b-k[0]) if k else 0))
    print(ent,sp,"first",S.median(first) if first else None)
    for k,v in sorted(allg.items()): g=sorted(x[0] for x in v); h=sorted(x[1] for x in v); print("  ",k,len(v),"gap p10/50/90",g[len(g)//10],S.median(g),g[len(g)*9//10],"after kick",S.median(h))
