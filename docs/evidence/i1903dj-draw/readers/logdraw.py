"""The logged party's draw: every member's casts with target, the threat hand-overs, and whom each creature struck when.

  logdraw.py RUN FROM TO
"""
import sys, importlib.util
from importlib.machinery import SourceFileLoader
from pathlib import Path
from collections import defaultdict
T = "/home/accoleon/wowmidnight/tools/mplus-compare/"; sys.path.insert(0, T)
l = SourceFileLoader("mc", T + "mplus-compare"); m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); sys.modules["mc"] = m; l.exec_module(m)
run, a, b = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
ref = m.resolve_ref(run, m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")))
actors, ab = ref.master(); pl = ref.players(); sp = m.Spells()
nm = lambda i, n=None: (pl[i]["spec"].split('-')[1] if i in pl else (actors.get(i) or {}).get("name", "?")) + (f"#{n}" if n else "")
for w in pl:
    print("==", nm(w)); print(" ", " | ".join(f"{ref.fs(e['timestamp']):.1f} {sp.name(e['abilityGameID'])}>{nm(e.get('targetID'), e.get('targetInstance'))}" for e in ref.events("Casts", "Friendlies", a, b) if e["type"] == "cast" and e.get("sourceID") == w and e["abilityGameID"] != 1))
print("== creatures' melee by victim (count from first to last)")
hit = defaultdict(lambda: defaultdict(list))
for e in ref.events("DamageTaken", "Friendlies", a, b):
    if e.get("abilityGameID") == 1 and e.get("targetID") in pl: hit[nm(e.get("sourceID"), e.get("sourceInstance") or 1)][nm(e["targetID"])].append(ref.fs(e["timestamp"]))
for c, v in sorted(hit.items(), key=lambda x: min(min(t) for t in x[1].values())): print(f"  {c:26}", "; ".join(f"{w} {len(t)} ({t[0]:.1f}-{t[-1]:.1f})" for w, t in v.items()))
