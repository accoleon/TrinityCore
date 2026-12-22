from lib import *
LUST={2825,32182,80353,390386,264667}; BURST={106951,102543,107574,13750}
def table(F):
    """one row a second of every gather with complete damage events: dict(f, s, n fighting, near, since the stand, lust, burst members running, seeds alive, damage)"""
    out=[]
    for f in F:
        o=f["o"]
        if o["outcome"]=="overlapped" or not o.get("damage"): continue
        tot=o["damage"]*o["fight_s"]; got=sum(x[4] for x in f["done"] if 0<=x[0]<=o["fight_s"])
        if got<.9*tot: continue
        ds=o.get("draw_s",-1); dead=collections.defaultdict(lambda:9e9)
        for s,m in f["deaths"]: dead[m]=min(dead[m],s)
        D=collections.Counter(); T=collections.Counter()
        for x in f["done"]: D[math.floor(x[0])]+=x[4]
        lu=f["lust"]; bu=[(s,n) for s,n,q in f["casts"] if q["spell"] in BURST]
        near={}
        for s,a,b,mv,u in f["stand"]: near.setdefault(math.floor(s),[]).append((a,b,mv))
        end=int(min(o["fight_s"],f["deaths"][0][0] if f["deaths"] else 9e9))
        for s in range(0,end):
            v=near.get(s)
            if not v: continue
            a=st.mean(x[0] for x in v); b=st.mean(x[1] for x in v)
            out.append(dict(f=f,s=s,n=a,near=b,since=s-ds if ds>=0 else None,lust=any(0<=s-l<40 for l in lu),burst=len({n for t,n in bu if 0<=s-t<20}),seed=sum(v for m,v in f["seeds"].items() if dead[m]>s),dmg=D[s],mv=st.mean(x[2] for x in v)))
    return out
if __name__=="__main__":
    F=load(); R=table(F); print(len(R),"seconds",len({id(r["f"]) for r in R}),"gathers", len({r["f"]["party"] for r in R}),"parties")
    B=lambda n: next(k for k,(a,b) in enumerate(((0,3),(3,5),(5,8),(8,12),(12,16),(16,99))) if a<=n<b)
    lab=["1-2","3-4","5-7","8-11","12-15","16+"]
    for nm,sel in (("stacked (80% near)",lambda r:r["near"]>=.8*r["n"]),("not stacked",lambda r:r["near"]<.8*r["n"])):
        for lu in(0,1):
            for bu in(0,1,2,3):
                g=collections.defaultdict(list)
                for r in R:
                    if r["n"]>=1 and sel(r) and r["lust"]==lu and r["burst"]==bu: g[B(r["n"])].append(r["dmg"]/r["seed"])
                if g: print(nm,"lust",lu,"burst",bu,"| damage over the seed by creatures fighting:","; ".join(f"{lab[k]}: {st.mean(v):.2f} ({len(v)})" for k,v in sorted(g.items())),"| seed curve 1.4n^.6: 2.1 2.9 4.2 5.6 7.0 8.1")
