import importlib.util,importlib.machinery,sys,glob,json,pickle,bisect,collections as C
from concurrent.futures import ProcessPoolExecutor
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
sys.argv=['x']; l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
def one(f):
    j=json.load(open(f)); rid=j['run_id']; c=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
    try: r=mc.resolve_ref(str(rid),c); pl=r.players(); act,ab=r.master(); ca=r.events('Casts','Friendlies',check=False); dt=r.events('DamageTaken','Friendlies',check=False); he=r.events('Healing','Friendlies',check=False)
    except Exception as x: return rid,None,str(x)[:80]
    nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q)) or str(q)
    hp=C.defaultdict(list); dmg=C.defaultdict(list); stag=C.defaultdict(list); loh=[]
    for e in dt:
        g=e.get('targetID'); t=r.fs(e['timestamp'])
        if g not in pl: continue
        if e.get('hitPoints') is not None and e.get('resourceActor')==2: hp[g].append((t,e['hitPoints'],e.get('maxHitPoints') or 1))
        dmg[g].append((t,e.get('amount',0),e['abilityGameID'],e.get('overkill')or 0))
        if e['abilityGameID']==124255: stag[g].append((t,e.get('amount',0)+e.get('absorbed',0)))
    for e in he:
        g=e.get('targetID')
        if g in pl and e.get('hitPoints') is not None and e.get('resourceActor')==2: hp[g].append((r.fs(e['timestamp']),e['hitPoints'],e.get('maxHitPoints') or 1))
        if nm(e['abilityGameID'])=='Lay on Hands': loh.append((r.fs(e['timestamp']),e.get('targetID'),e.get('amount',0),e.get('overheal',0)))
    for v in hp.values(): v.sort()
    cs=[(r.fs(e['timestamp']),e['sourceID'],nm(e['abilityGameID']),e['abilityGameID'],e.get('targetID')) for e in ca if e['type']=='cast' and e.get('sourceID') in pl]
    return rid,dict(level=j.get('level') or j.get('key_level') or j.get('mythic_level'),pl={g:(p['spec'],p['role']) for g,p in pl.items()},hp=dict(hp),dmg=dict(dmg),stag=dict(stag),casts=cs,loh=loh),''
if __name__=='__main__':
    with ProcessPoolExecutor(12) as p: R=list(p.map(one,sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json'))))
    pickle.dump({a:b for a,b,_ in R if b},open('logs.pkl','wb'))
    for a,b,e in R: print(a,e or (b['level'],[v[0] for v in b['pl'].values()][:5],len(b['casts'])))
