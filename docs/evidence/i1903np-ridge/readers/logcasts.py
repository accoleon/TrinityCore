import sys,types,importlib.util,importlib.machinery,json,glob,collections as C,pickle
sys.argv=['x']; W='/home/accoleon/wowmidnight/'
sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); out=[]
BOSS={3207:241812,3208:244100,3209:246404}
import re
OUT={}
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    d=json.load(open(f))
    if d['run_id'] not in(24953478,23351536,24460440,23320902,26968381): continue
    r=mc.resolve_ref(str(d['run_id']),cache); act,ab=r.master(); pl=r.players()
    c=r.events('Casts','Friendlies',check=False)
    OUT[d['run_id']]=dict(pl={i:(p['spec'],p['role']) for i,p in pl.items()},ab={k:(v.get('name') if isinstance(v,dict) else v) for k,v in ab.items()},casts=[(r.fs(e['timestamp']),e['sourceID'],e['abilityGameID'],e.get('type'),e.get('x'),e.get('y'),e.get('hitPoints'),e.get('maxHitPoints'),e.get('targetID')) for e in c if e.get('sourceID') in pl])
    print(d['run_id'],len(OUT[d['run_id']]['casts']))
pickle.dump(OUT,open('casts.pkl','wb'),-1)
