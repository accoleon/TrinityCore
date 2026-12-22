"""Writes heal.json, the healing events of 26582959 from the local Warcraft Logs cache.  usage: uv run --with click python heal_events.py"""
import importlib.machinery, importlib.util, json, sys, collections
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare"))
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); loader.exec_module(mpc)
cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
out={}
for run in (26582959,27596246,27681167,27700909,22980036):
    rec=json.loads((ROOT/f"docs/reference/mplus/den-of-nalorakk/{run}.json").read_text())
    ref=mpc.resolve_ref(str(run),cache); pull=next(p for p in rec["pulls"] if p["wow_encounter_id"]==3207); lo,hi=pull["fight_start_s"],pull["fight_end_s"]
    pl={str(k):v['spec'] for k,v in ref.players().items()}; _,ab=ref.master()
    try: ev=ref.events("Healing","Friendlies",lo-5,hi)
    except mpc.Fail as e: print(run,'no healing',e); continue
    out[run]=dict(players=pl,abilities={str(k):v for k,v in ab.items()},heal=[dict(t=round(ref.fs(e["timestamp"])-lo,3),**{k:e.get(k) for k in ("type","sourceID","targetID","abilityGameID","amount","overheal","absorb","hitPoints","maxHitPoints","tick","extraAbilityGameID")}) for e in ev])
    c=collections.Counter(); r=collections.Counter()
    for e in out[run]["heal"]:
        if e['type']=='heal' and str(e['targetID']) in pl: c[pl[str(e['targetID'])]]+=e['amount'] or 0; r[pl[str(e['targetID'])]]+=(e['amount'] or 0)+(e['overheal'] or 0)
    print(run,round(hi-lo),{k:(round(v/(hi-lo)/1e3),round(r[k]/(hi-lo)/1e3)) for k,v in c.items()}, collections.Counter(e['type'] for e in out[run]['heal']))
json.dump(out,open('heal.json','w'))
