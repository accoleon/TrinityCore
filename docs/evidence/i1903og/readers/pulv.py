import importlib.util,importlib.machinery,sys,glob,json,pickle,collections as C
from concurrent.futures import ProcessPoolExecutor
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
sys.argv=['x']; l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
def one(f):
    j=json.load(open(f)); rid=j['run_id']
    try:
        r=mc.resolve_ref(str(rid),mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); pl=r.players(); act,ab=r.master()
        en=r.events('Casts','Enemies',check=False); dt=r.events('DamageTaken','Friendlies',check=False)
    except Exception as x: return rid,None,str(x)[:90]
    ids={1241463,1240280}
    return rid,dict(pl={g:(p['spec'],p['role']) for g,p in pl.items()},cast=[(r.fs(e['timestamp']),e['type'],e['abilityGameID'],e['sourceID'],e.get('sourceInstance'),e.get('x'),e.get('y')) for e in en if e.get('abilityGameID') in ids],
      hit=[(r.fs(e['timestamp']),e['targetID'],e.get('amount',0),e.get('absorbed',0),e.get('unmitigatedAmount'),e.get('hitType'),e.get('x'),e.get('y')) for e in dt if e['abilityGameID']==1240280 and e.get('targetID') in pl]),''
if __name__=='__main__':
    with ProcessPoolExecutor(8) as p: R=list(p.map(one,sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json'))))
    P={a:b for a,b,_ in R if b}; pickle.dump(P,open('/tmp/i1903og/pulv.pkl','wb'))
    n=C.Counter(); tot=C.Counter()
    for a,b,e in R:
        if e: print(a,e); continue
        c=[x for x in b['cast'] if x[2]==1240280 and x[1]=='cast']; tot['casts']+=len(c)
        for h in b['hit']: n[b['pl'][h[1]][1]]+=1
        q=sorted((round(x[0],1),x[1],x[2]) for x in b['cast'])
        if len(tot)<9 and a in(22537757,24460440): print(a,q[:12],b['hit'][:6])
    print(tot,n)
