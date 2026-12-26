import importlib.util,importlib.machinery,sys,pickle,collections as C
from concurrent.futures import ProcessPoolExecutor
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']; sys.argv=['x']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
def one(k):
    r=mc.resolve_ref(str(k),mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); pl=r.players(); act,ab=r.master()
    nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q)) or str(q)
    tk=[g for g,p in pl.items() if any(z in p['spec'] for z in('Brew','Warrior-Protection','Paladin-Protection','Guardian','Blood','Vengeance'))][0]
    src=lambda e:(e.get('sourceID'),e.get('sourceInstance') or 1); tgt=lambda e:(e.get('targetID'),e.get('targetInstance') or 1)
    def ev(a,b):
        try: return list(r.events(a,b,check=False))
        except Exception: return []
    dt=ev('DamageTaken','Friendlies')
    sw=[(r.fs(e['timestamp']),src(e),e.get('hitType'),e.get('targetID'),e.get('amount',0),e.get('absorbed',0)) for e in dt if e['abilityGameID']==1]
    ec=[(r.fs(e['timestamp']),src(e),e['type'],e['abilityGameID'],nm(e['abilityGameID']),e.get('x'),e.get('y')) for e in ev('Casts','Enemies')]
    pos=[]
    for e in ev('Casts','Friendlies')+dt+ev('Healing','Friendlies'):
        who=e.get('sourceID') if e.get('resourceActor')==1 else e.get('targetID')
        if who==tk and e.get('x') is not None: pos.append((r.fs(e['timestamp']),e['x']/100,e['y']/100))
    cpos=C.defaultdict(list)
    for e in ev('DamageDone','Friendlies'):
        if e.get('resourceActor')==2 and e.get('x') is not None: cpos[tgt(e)].append((r.fs(e['timestamp']),e['x']/100,e['y']/100,e.get('facing')))
    deb=[(r.fs(e['timestamp']),tgt(e),e['type'],e['abilityGameID'],nm(e['abilityGameID']),e.get('sourceID')) for e in ev('Debuffs','Enemies')]
    fc=[(r.fs(e['timestamp']),e.get('sourceID'),e['abilityGameID'],nm(e['abilityGameID']),e.get('targetID')) for e in ev('Casts','Friendlies') if e['type']=='cast' and e.get('sourceID') in pl]
    return str(k),dict(lvl=r.record.get('mythic_level'),tk=tk,pl=pl,npc={i:(a.get('gameID'),a.get('name')) for i,a in act.items()},sw=sorted(sw,key=lambda x:x[0]),ec=sorted(ec,key=lambda x:x[0]),pos=sorted(set(pos)),cpos={a:sorted(b) for a,b in cpos.items()},deb=sorted(deb,key=lambda x:x[0]),fc=sorted(fc,key=lambda x:x[0]))
def safe(k):
    try: return one(k)
    except Exception as e: return str(k),repr(e)[:200]
if __name__=='__main__':
    T=pickle.load(open('an/tombcasts.pkl','rb'))
    with ProcessPoolExecutor(12) as p: R=dict(p.map(safe,sorted(T,key=str)))
    pickle.dump(R,open('/tmp/oq/logs.pkl','wb'))
    for k,v in R.items(): print(k,v if isinstance(v,str) else (v['lvl'],v['pl'][v['tk']]['spec'],len(v['sw']),len(v['ec']),len(v['pos']),sum(map(len,v['cpos'].values())),len(v['deb'])))
