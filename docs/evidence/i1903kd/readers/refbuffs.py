import sys,pickle,importlib.machinery,importlib.util
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path.insert(0,str(ROOT/'tools/lib'))
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
r=mpc.resolve_ref('26582959',mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')); o=[]
for a,b in((0,215.5),(909,1146),(1414,1646)):
    o+=[(r.fs(e['timestamp']),e) for e in r.events('Buffs','Friendlies',a,b)]
pickle.dump(o,open(sys.argv[1],'wb')); print(len(o))
