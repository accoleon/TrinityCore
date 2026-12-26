import sys,importlib.machinery,importlib.util,math
from pathlib import Path
R=Path('/home/accoleon/wowmidnight')
sys.path[:0]=[str(R/'tools/mplus-ref'),str(R/'tools/lib')]
l=importlib.machinery.SourceFileLoader('mr',str(R/'tools/mplus-ref/mplus-ref')); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mr',l)); sys.modules['mr']=m; l.exec_module(m)
mpc=m.load_tool("mplus_compare",m.COMPARE)
import inspect
O={"berry478":(4297,-4982),"salmon458":(4219,-5088),"salmon498":(4248,-5170),"barrel453":(4309,-5179),"barrel469":(4116,-5127),"barrel479":(4348,-5170),"barrel492":(4124,-5115),"berry480":(4166,-4972)}
def ref(rid): return mpc.resolve_ref(rid,mpc.WclCache(m.runtime_root()/"cache"/"warcraftlogs"))
