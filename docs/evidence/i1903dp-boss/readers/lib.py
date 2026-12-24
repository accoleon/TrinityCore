import sys,importlib.util
from importlib.machinery import SourceFileLoader
from pathlib import Path
T="/home/accoleon/wowmidnight/tools/mplus-compare/"; sys.path[:0]=[T,"/home/accoleon/wowmidnight/tools/mplus-ref"]
l=SourceFileLoader("mc",T+"mplus-compare"); m=importlib.util.module_from_spec(importlib.util.spec_from_loader("mc",l)); sys.modules["mc"]=m; l.exec_module(m)
RUN=["26019547","26582959","26968381","26976463","27177711","27217303","27263458"]
def ref(r): return m.resolve_ref(r,m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")))
