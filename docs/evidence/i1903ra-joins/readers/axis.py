import sys; sys.argv=['x','24460440','x']; 
import importlib.util, importlib.machinery
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W + 'tools/lib', W + 'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l)
mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
r=mc.resolve_ref('24460440',mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); a,_=r.master(); P=r.positions(); n=0
for k,v in P.items():
    q=a.get(int(k.split('.')[0]),{})
    if q.get('type')=='NPC' and not q.get('petOwner') and n<12: n+=1; print(q.get('gameID'),q['name'],v[0][:3])
