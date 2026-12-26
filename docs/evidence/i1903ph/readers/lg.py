import sys,importlib.util,importlib.machinery,pickle,os
W='/home/accoleon/wowmidnight/'
def load(run):
    f=f'/home/accoleon/wowmidnight-runtime/evidence/i1903ph/work/log{run}.pkl'
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    a=sys.argv; sys.argv=['x']; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
    l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
    r=mc.resolve_ref(str(run),mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); act,ab=r.master(); pl=r.players(); ev={}
    print({k:v[:3] for k,v in r.coverage().items()},file=sys.stderr)
    for k in r.coverage():
        try: L=r.events(k[0],k[1],check=False)
        except Exception as e: print(k,e,file=sys.stderr); continue
        for e in L: e['s']=r.fs(e['timestamp'])
        ev[k[0],k[1]]=L
    o=dict(act=act,ab=ab,pl=pl,ev=ev); pickle.dump(o,open(f,'wb'),-1); sys.argv=a; return o
if __name__=='__main__':
    for x in sys.argv[1:]:
        o=load(x); print(x,{k:len(v) for k,v in o['ev'].items()}); print({i:(p['spec'],p['role']) for i,p in o['pl'].items()}); print({k:v[0] for k,v in o['ev'].items() if v and k[0] in('Casts','DamageDone')})
