import importlib.machinery, importlib.util, sys, math
sys.argv=[sys.argv[0]]
src=open("/home/accoleon/wowmidnight/stacks/active/i1903go/tree/docs/evidence/i1903ep/ref_offerings.py").read().split("\nfor rid in sys.argv")[0]
exec(src)
for rid,a,b in (("26582959",236,272),):
    r=mpc.resolve_ref(rid,C); pl=r.players(); 
    print({x:p["spec"] for x,p in pl.items()})
    names=lambda i: pl[i]["spec"] if i in pl else i
    ol=[x for x,p in pl.items() if "Outlaw" in p["spec"]][0]
    for e in r.events("Casts","Friendlies",check=False):
        t=r.fs(e["timestamp"])
        if a-22<=t<=b and e.get("sourceID")==ol: print(round(t,1),e["type"],e.get("abilityGameID"),e.get("targetID"))
