import sys; sys.path.insert(0,str(__import__("pathlib").Path(__file__).resolve().parent.parent / "i1903hp"))
from dps_compare import *
from pathlib import Path
FIN={22568,441591,441585,285381,1079}
cache=mpc.WclCache(mpc.runtime_root()/"cache"/"warcraftlogs"); G=[0,0]
for f in sorted(Path("/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk").glob("*.json")):
    try:
        ref=mpc.resolve_ref(f.stem,cache); pl=[a for a,v in ref.players().items() if "Feral" in v["spec"]]
        if not pl: continue
        C=[e for e in ref.events("Casts",extra_ok=False,check=False) if e.get("sourceID") in pl and e["type"]=="cast"]; D=[e for e in ref.events("DamageDone",check=False) if e.get("sourceID") in pl and e["abilityGameID"]==1079]
        bites=[e for e in C if e["abilityGameID"] in (22568,441591,441585)]; free=[e for e in bites if e.get("classResources") and len(e["classResources"])<2]
        t=[e for e in D if e.get("tick")]
        print(f.stem,ref.label,"bites",len(bites),"free",len(free),"rip ticks",len(t),"tick share %.2f%%"%(100*len(free)/max(1,len(t))),"distinct targets/tick time")
        G[0]+=len(free); G[1]+=len(t)
    except mpc.Fail as e: print(f.stem,e)
print(G, G[0]/G[1])
