import importlib.machinery, importlib.util, sys, types
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0,'/home/accoleon/wowmidnight/tools')
def load():
    p='/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'
    l=importlib.machinery.SourceFileLoader('mpc',p); s=importlib.util.spec_from_loader('mpc',l); m=importlib.util.module_from_spec(s); sys.modules['mpc']=m; sys.argv=[p]; l.exec_module(m); return m
