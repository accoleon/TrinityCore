import sys,importlib.machinery,importlib.util,math,pickle,json
from collections import namedtuple
R='/home/accoleon/wowmidnight/tools/mplus-ref'; sys.path.insert(0,R)
def lt(n,p):
    l=importlib.machinery.SourceFileLoader(n,p); m=importlib.util.module_from_spec(importlib.util.spec_from_loader(n,l)); sys.modules[n]=m; l.exec_module(m); return m
mr=lt('mplus_ref_tool',R+'/mplus-ref'); import corridor as cor, route as rte
mpc=lt('mplus_compare','/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare')
S=namedtuple('S','id entry x y z')
spawns=[S(int(a),int(b),float(x),float(y),0.) for a,b,x,y in (l.split('\t') for l in open('/tmp/ne/spawns.tsv').read().split('\n')[1:] if l)]
def ref(r): return mpc.resolve_ref(str(r),mpc.WclCache(mr.runtime_root()/'cache'/'warcraftlogs'))

"""What each log's tank did between the first gather's end and the next pull: enemies' first/last seconds."""
import collections
for r in sys.argv[1:]:
    x=ref(r); f=lambda e:x.fs(e['timestamp']); A=x.master()[0]; life={}
    for e in x.events('DamageDone','Friendlies',0,260,check=False):
        k=(e['targetID'],e.get('targetInstance',0)); a,b,d=life.get(k,(f(e),f(e),0)); life[k]=(a,f(e),d+(e.get('amount') or 0)+(e.get('absorbed') or 0))
    print('==',r); 
    for k,(a,b,d) in sorted(life.items(),key=lambda z:z[1]):
        g=(A.get(k[0]) or {}); 
        if d>1e6: print('  ',g.get('gameID'),g.get('name'),round(a),round(b),round(d/1e6,1))
