import sys; sys.argv=["x"]
exec(open("/tmp/cm/tref.py").read().split("for rid")[0])
import collections
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,c); ac,_=r.master(); p=r.players(); T=collections.defaultdict(list); casts=collections.Counter()
    for e in m.ref_damage_events(r,0,None):
        if (ac.get(e.get("targetID")) or {}).get("gameID")==246591: T[e["targetID"],e.get("targetInstance")].append((r.fs(e["timestamp"]),e.get("amount",0)+e.get("absorbed",0)))
    n=sum(1 for e in r.events("Casts",check=False) if e["type"]=="cast" and e.get("sourceID") in p and (ac.get(e.get("targetID")) or {}).get("gameID")==246591)
    X=[(v[-1][0]-v[0][0],sum(a for _,a in v)) for v in T.values()]
    # whole kills only
    K=[x for x in X if x[1]>1.2e6]
    print(rid,"tombs",len(X),"killed by damage",len(K),"first to last hit median",round(st.median(x[0] for x in K),1),"p90",round(sorted(x[0] for x in K)[int(.9*len(K))],1),"damage/s on it k median",round(st.median(x[1]/max(.5,x[0]) for x in K)/1e3),"all members' casts at tombs",n)
