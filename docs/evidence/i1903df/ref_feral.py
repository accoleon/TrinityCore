#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
"""ref_feral.py [REF] - the reference Feral (default run 26582959): per ability direct/tick hits, mean amount and distinct
targets per cast; the cast sequence with combo-point-free context (time, spell, targets damaged in that second)."""
import importlib.machinery, importlib.util, os, sys
from collections import defaultdict
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); sys.modules["mpc"] = mpc
loader.exec_module(mpc)
sel = sys.argv[1] if len(sys.argv) > 1 else "26582959"
ref = mpc.resolve_ref(sel, mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
pl = ref.players()
feral = [a for a, p in pl.items() if p["spec"] == "Druid-Feral"][0]
hi = float(os.environ.get("REF_END", "270.003"))
ev = [e for e in mpc.ref_damage_events(ref, 0, hi) if e.get("sourceID") == feral and e["type"] == "damage"]
casts = [e for e in ref.events("Casts", "Friendlies", 0, hi) if e.get("sourceID") == feral and e["type"] == "cast"]
names = {}
ab = defaultdict(lambda: {"tick": [0, 0], "direct": [0, 0], "tg": set()})
bins = defaultdict(set)
for e in ev:
    k = "tick" if e.get("tick") else "direct"
    a = ab[e["abilityGameID"]]
    a[k][0] += 1; a[k][1] += e.get("amount", 0) + e.get("absorbed", 0)
    a["tg"].add((e["targetID"], e.get("targetInstance", 0)))
    bins[int(ref.fs(e["timestamp"]))].add((e["targetID"], e.get("targetInstance", 0)))
print("spell     direct n / mean      tick n / mean   distinct targets")
for s, a in sorted(ab.items(), key=lambda kv: -(kv[1]["tick"][1] + kv[1]["direct"][1])):
    d, t = a["direct"], a["tick"]
    print(f"{s:<9} {d[0]:>6} / {d[1]/d[0] if d[0] else 0:>9.0f}  {t[0]:>6} / {t[1]/t[0] if t[0] else 0:>9.0f}  {len(a['tg'])}")
print("\ncast sequence: fight s, spell id, targets damaged by the Feral in that 1-s bin")
for e in casts:
    t = ref.fs(e["timestamp"])
    print(f"{t:7.1f} {e['abilityGameID']:>8} {len(bins.get(int(t), ()))}")
