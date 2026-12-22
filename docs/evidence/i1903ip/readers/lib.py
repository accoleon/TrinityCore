import importlib.machinery, importlib.util, sys,json
from pathlib import Path
from collections import defaultdict,Counter
ROOT=Path("/home/accoleon/wowmidnight")
l=importlib.machinery.SourceFileLoader("mpc",str(ROOT/"tools/mplus-compare/mplus-compare")); sys.path.insert(0,str(ROOT/"tools/lib"))
s=importlib.util.spec_from_loader("mpc",l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
cache=mpc.WclCache(mpc.runtime_root()/"cache"/"warcraftlogs")
RUNS={}
for p in (ROOT/"docs/reference/mplus/den-of-nalorakk").glob("*.json"): RUNS[p.stem]=json.loads(p.read_text())["mythic_level"]
def ref(x): return mpc.resolve_ref(x,cache)
