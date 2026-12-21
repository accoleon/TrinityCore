import importlib.machinery, importlib.util, sys
from collections import defaultdict
loader = importlib.machinery.SourceFileLoader("mpc", "/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); sys.modules["mpc"] = mpc
loader.exec_module(mpc)
ref = mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
pl = ref.players(); feral = [a for a, p in pl.items() if p["spec"] == "Druid-Feral"][0]
sid = int(sys.argv[1]); lo = float(sys.argv[2]); hi = float(sys.argv[3])
ev = [e for e in mpc.ref_damage_events(ref, lo, hi) if e.get("sourceID") == feral and e.get("abilityGameID") == sid]
per = defaultdict(list)
for e in ev:
    per[(e["targetID"], e.get("targetInstance", 0))].append(f'{ref.fs(e["timestamp"]):.1f}{"t" if e.get("tick") else "d"}{e["type"][0]}')
for k, v in list(per.items())[:6]:
    print(k, " ".join(v))
for e in ref.events("Buffs", "Friendlies", lo, hi) if False else []:
    pass
