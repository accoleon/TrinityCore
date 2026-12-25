import sys,importlib.machinery,importlib.util,math,pickle,json
from collections import namedtuple
R='/home/accoleon/wowmidnight/tools/mplus-ref'; sys.path.insert(0,R)
def lt(n,p):
    l=importlib.machinery.SourceFileLoader(n,p); m=importlib.util.module_from_spec(importlib.util.spec_from_loader(n,l)); sys.modules[n]=m; l.exec_module(m); return m
mr=lt('mplus_ref_tool',R+'/mplus-ref'); import corridor as cor, route as rte
mpc=lt('mplus_compare','/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare')
S=namedtuple('S','id entry x y z')
spawns=[S(int(a),int(b),float(x),float(y),0.) for a,b,x,y in (l.split('\t') for l in open(__file__.rsplit('/',1)[0]+'/spawns.tsv').read().split('\n')[1:] if l)]
def ref(r): return mpc.resolve_ref(str(r),mpc.WclCache(mr.runtime_root()/'cache'/'warcraftlogs'))
def log(r):
    x=ref(r); return x,mr.corridor_log(mpc,x,str(r),spawns)
