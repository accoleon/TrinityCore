import importlib.machinery,importlib.util,json,collections
from pathlib import Path
ROOT=Path("/home/accoleon/wowmidnight")
l=importlib.machinery.SourceFileLoader("mpc",str(ROOT/"tools/mplus-compare/mplus-compare")); s=importlib.util.spec_from_loader("mpc",l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
cache=mpc.WclCache(mpc.runtime_root()/"cache"/"warcraftlogs"); ref=mpc.resolve_ref("26582959",cache)
LO,HI=270.0,507.5
actors,ab=ref.master(); pl=ref.players()
def ev(k,h="Friendlies",a=LO-15,b=HI): return [dict(e,s=ref.fs(e["timestamp"])-LO) for e in ref.events(k,h,a,b,check=False)]
