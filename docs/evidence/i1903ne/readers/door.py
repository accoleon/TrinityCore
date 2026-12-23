import sys,importlib.util,importlib.machinery
sys.argv=['x']; W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
import pickle
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); R=pickle.load(open('refs.pkl','rb'))
for r in sorted(R,key=lambda r:(r['lv'],r['run'])):
    f=mc.resolve_ref(str(r['run']),cache); pos=f.positions()
    a=[x for x in r['bosses'] if x[0]==246404][0][1]
    T=min(t for u in r['U'].values() if u['entry']==246404 for t,*_ in u['ev'] if t>=a-5)
    out=[]
    for i,(sp,ro) in r['pl'].items():
        v=[p for k,ps in pos.items() if k.split('.')[0]==str(i) for p in ps if T-4<=p[0]<=T+14]
        v.sort()
        b=[p for p in v if p[0]<=T]; 
        o=[p for p in v if p[2]<4954 and p[0]>T]   # x of the world is the log's y
        out.append(f"{sp.split('-')[-1][:6]}{'*' if ro=='tank' else ''} {b and round(b[-1][2])}@{b and round(b[-1][0]-T,1)}"+(f" OUT till {o[-1][0]-T:.1f}" if o else ''))
    print('+%d %s'%(r['lv'],r['run']),'; '.join(out))
