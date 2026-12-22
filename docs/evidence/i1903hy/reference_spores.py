import sys; sys.path.insert(0,str(__import__("pathlib").Path(__file__).resolve().parent.parent / "i1903hp"))
from dps_compare import *
cache=mpc.WclCache(mpc.runtime_root()/"cache"/"warcraftlogs"); 
from pathlib import Path
for f in sorted(Path("/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk").glob("*.json")):
    r=json.loads(f.read_text())
    try:
        ref=mpc.resolve_ref(f.stem,cache); P=ref.players(); p=next(p for p in r["pulls"] if p["wow_encounter_id"]==3207); lo,hi=p["fight_start_s"],p["fight_end_s"]
        for host in("Friendlies","Enemies"):
            for ty in ("Debuffs",):
                try: E=ref.events(ty,host,lo,hi,extra_ok=True,check=False)
                except Exception as e: E=[]
                A=collections.Counter(P[e["targetID"]]["spec"] for e in E if e.get("abilityGameID")==1234846 and e.get("targetID") in P and e["type"] in("applydebuff","applydebuffstack"))
                if A: print(f.stem,r.get("mythic_level") or r.get("key_level"),round(hi-lo),ty,host,dict(A))
        D=[e for e in ref.events("DamageTaken",lo_s=lo,hi_s=hi,check=False) if e["abilityGameID"]==1234846 and e["targetID"] in P]
        print(f.stem, r.get("mythic_level") or r.get("key_level"),"ticks",dict(collections.Counter(P[e["targetID"]]["spec"] for e in D)))
    except Exception as e: print(f.stem,repr(e)[:100])
