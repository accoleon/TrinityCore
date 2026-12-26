"""raw.py OUT: every melee swing on a player in the stored logs, one JSON line each."""
import sys, json, os, importlib.machinery, importlib.util
sys.dont_write_bytecode = True
ROOT = "/home/accoleon/wowmidnight/tools/mplus-compare"; sys.path.insert(0, ROOT)
ld = importlib.machinery.SourceFileLoader("mplus_compare", ROOT + "/mplus-compare"); sp = importlib.util.spec_from_loader("mplus_compare", ld)
MC = importlib.util.module_from_spec(sp); sys.modules["mplus_compare"] = MC; ld.exec_module(MC)
D = "/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk"
cache = MC.WclCache(MC.runtime_root() / "cache" / "warcraftlogs")
if __name__ == "__main__":
    out = open(sys.argv[1], "w")
    for i in sorted(p[:-5] for p in os.listdir(D) if p[:-5].isdigit()):
        try:
            r = MC.resolve_ref(i, cache); pl = r.players(); act, _ = r.master(); n = 0; ex = None
            for e in r.events("DamageTaken", "Friendlies", check=False):
                if e.get("abilityGameID") != 1 or e.get("targetID") not in pl or e.get("sourceID") in pl: continue
                s = act.get(e.get("sourceID"), {})
                n += 1; ex = ex or e
                out.write(json.dumps(dict(run=i, lvl=r.record["mythic_level"], t=r.fs(e["timestamp"]), src=s.get("gameID"), name=s.get("name"), inst=e.get("sourceInstance", 0),
                    who=e["targetID"], spec=pl[e["targetID"]]["spec"], role=pl[e["targetID"]]["role"], **{k: e.get(k) for k in ("amount","unmitigatedAmount","mitigated","absorbed","blocked","overkill","hitType","buffs","hitPoints","maxHitPoints","armor","resourceActor")})) + "\n")
            print(i, r.record["mythic_level"], n, [p["spec"] for p in pl.values()], json.dumps(ex)[:500] if i == "22980036" else "")
        except (Exception, SystemExit) as x: print(i, "not read", type(x).__name__, str(x)[:100])
