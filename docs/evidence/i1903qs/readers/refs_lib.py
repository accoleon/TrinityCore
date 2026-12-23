import sys, importlib.util, importlib.machinery, pickle, json, glob
P='/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'
sys.dont_write_bytecode=True
l=importlib.machinery.SourceFileLoader('mc',P); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
wc=mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')

