import sys,types,importlib.util,importlib.machinery,json,glob,collections as C,pickle
sys.argv=['x']; W='/home/accoleon/wowmidnight/'
sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); out=[]
BOSS={3207:241812,3208:244100,3209:246404}
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    d=json.load(open(f)); lv=d['mythic_level']; w=d.get('wcl') or {}
    if not w.get('report') or not d['pulls']: continue
    if lv<19: continue
    try: r=mc.resolve_ref(str(d['run_id']),cache); act,ab=r.master(); pl=r.players()
    except Exception as e: print(d['run_id'],lv,'NO',str(e)[:120]); continue
    cov=r.coverage()
    dd=r.events('DamageDone','Friendlies',check=False); src='done'
    te=r.events('DamageTaken','Enemies',check=False)
    if len(te)>len(dd): dd=te; src='taken'
    dt=r.events('DamageTaken','Friendlies',check=False); de=r.events('Deaths','Friendlies',check=False); dee=r.events('Deaths','Enemies',check=False)
    print(d['run_id'],lv,d['clear_time_ms']//1000,w['report'],w['fight'],'dd',src,len(dd),'dt',len(dt),{k[0]+k[1][:1]:v[:3] for k,v in cov.items() if k[0] in('DamageDone','DamageTaken')},flush=True)
    U={}
    own=r.owner()
    for e in dd:
        if e.get('targetIsFriendly') or e.get('targetID') in pl or e.get('type')!='damage': continue
        k=(e['targetID'],e.get('targetInstance',0)); a=act.get(k[0],{})
        if a.get('type')!='NPC' : continue
        u=U.setdefault(k,dict(entry=a.get('gameID'),name=a.get('name'),ev=[],hit=[])); t=r.fs(e['timestamp'])
        u['ev'].append((t,e.get('amount',0)+e.get('absorbed',0),e.get('hitPoints') if e.get('resourceActor')==2 else None,e.get('maxHitPoints') if e.get('resourceActor')==2 else None,e.get('sourceID') if e.get('sourceID') in pl else own.get(e.get('sourceID')),e.get('overkill',0),e.get('x') if e.get('resourceActor')==2 else None,e.get('y')))
    tank=[i for i,p in pl.items() if p['role']=='tank']
    for e in dt:
        k=(e.get('sourceID'),e.get('sourceInstance',0)); a=act.get(k[0],{})
        if a.get('type')!='NPC' or e.get('type')!='damage' or e['targetID'] not in pl: continue
        u=U.setdefault(k,dict(entry=a.get('gameID'),name=a.get('name'),ev=[],hit=[])); u['hit'].append((r.fs(e['timestamp']),e['targetID'] in tank,e.get('amount',0)+e.get('absorbed',0),e.get('unmitigatedAmount',0) or 0,e.get('abilityGameID')))
    out.append(dict(run=d['run_id'],lv=lv,clear=d['clear_time_ms']/1000,rep=w['report'],fight=w['fight'],bosses=[(BOSS[p['wow_encounter_id']],p['fight_start_s'],p['fight_end_s'],p['is_success']) for p in d['pulls']],U=U,ab=ab,pl={i:(p['spec'],p['role']) for i,p in pl.items()},deaths=[(r.fs(e['timestamp']),e['targetID']) for e in de if e.get('targetID') in pl],edeaths=[(r.fs(e['timestamp']),e['targetID'],e.get('targetInstance',0)) for e in dee]))
pickle.dump(out,open('refs.pkl','wb'),-1)
