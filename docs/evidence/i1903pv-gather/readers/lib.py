import importlib.util,importlib.machinery,sys,sqlite3,collections as C,statistics as S
W_='/home/accoleon/wowmidnight/'; sys.path[:0]=[W_+'tools/lib',W_+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W_+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
N={268:'Brew',65:'HolyPal',62:'Arcane',261:'Sub',266:'Demo'}
def ref():
    r=mc.resolve_ref('24460440',mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); return r
