import importlib.util,importlib.machinery,sys,sqlite3,collections as C,statistics as S,math
W_='/home/accoleon/wowmidnight/'; sys.path[:0]=[W_+'tools/lib',W_+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W_+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
REFS=('24460440','23351536','23320902','24953478','26582959','26019547','27677950')
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
def ref(x): return mc.resolve_ref(x,cache)
def key(e,w): return (e.get(w+'ID'),e.get(w+'Instance',0))
def q(v): 
    v=sorted(v); n=len(v)
    return '-' if not n else '%.3g/%.3g/%.3g'%(v[int(.1*(n-1))],S.median(v),v[int(.9*(n-1))])
