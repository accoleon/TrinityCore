import importlib.machinery,importlib.util,sys,json,pathlib
sys.dont_write_bytecode=True
R='/home/accoleon/wowmidnight/';sys.path[:0]=[R+'tools/lib',R+'tools/mplus-compare']
RUNS=sorted(p.stem for p in pathlib.Path(R+'docs/reference/mplus/den-of-nalorakk').glob('*.json'))
l=importlib.machinery.SourceFileLoader('mc',R+'tools/mplus-compare/mplus-compare');s=importlib.util.spec_from_loader('mc',l);m=importlib.util.module_from_spec(s);sys.modules['mc']=m;l.exec_module(m)
C=m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
def ref(r): return m.resolve_ref(r,C)
def level(r): return json.load(open(R+f'docs/reference/mplus/den-of-nalorakk/{r}.json'))['mythic_level']
