# the logged Avatars of Determination: their casts by time from the first event, for every stored log. usage: avatar.py
import sys,importlib.util,importlib.machinery,json,glob,collections as C,pickle
sys.argv=['x']; W='/home/accoleon/wowmidnight/'
sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
OUT={}
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    d=json.load(open(f))
    try:
        r=mc.resolve_ref(str(d['run_id']),cache); act,ab=r.master(); ev=r.events('Casts','Enemies',check=False)
    except BaseException as e: print(d['run_id'],type(e).__name__,str(e)[:90]); continue
    av={i for i,a in act.items() if (a.get('gameID') if isinstance(a,dict) else None)==241869}
    U=C.defaultdict(list)
    for e in ev:
        if e.get('sourceID') in av: U[(e['sourceID'],e.get('sourceInstance',1))].append((round(r.fs(e['timestamp']),1),e['type'],e['abilityGameID']))
    OUT[d['run_id']]=dict(U)
    for k,v in U.items(): print(d['run_id'],k,[(t if i==0 else round(t-v[0][0],1),'B' if ty=='begincast' else 'C',a) for i,(t,ty,a) in enumerate(v) if a>10])
pickle.dump(OUT,open('avatar.pkl','wb'))
