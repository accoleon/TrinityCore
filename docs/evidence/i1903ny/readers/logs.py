"""The stored +18 to +25 logs of the dungeon through mplus-compare's cache reader."""
import importlib.machinery, importlib.util, sys
R = "/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/mplus-compare")
_l = importlib.machinery.SourceFileLoader("mc", R)
mc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", _l))
_l.exec_module(mc)
RUNS = {22537757: 20, 22980036: 21, 24884139: 19, 26019547: 24, 26135323: 18, 26582959: 24, 26968381: 24, 26976463: 24,
        27177711: 24, 27217303: 24, 27263458: 24, 27596246: 25, 27681167: 23, 27700909: 22}
cache = mc.WclCache(mc.runtime_root() / "cache" / "warcraftlogs")
def runs(only=None):
    for r, k in RUNS.items():
        if only and r not in only:
            continue
        yield r, k, mc.resolve_ref(str(r), cache)
def pulls(ref, name):
    return [p for p in ref.record["pulls"] if p.get("boss") == name]
