import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)));import ref_hits as X,collections as C
for sel in sys.argv[1:]:
    r=X.mpc.resolve_ref(sel,X.mpc.WclCache(X.mpc.runtime_root()/'cache'/'warcraftlogs'));pl=r.players();fs=r.fs
    f=next(k for k,v in pl.items() if 'Feral' in v['spec']);print(r.label,pl[f],{k:v for k,v in r.coverage().items()})
    ec=r.events('Casts','Enemies',None,None,check=False);b=[fs(e['timestamp']) for e in ec if e['abilityGameID'] in(1234681,1235125) and e['type']=='cast'];s=[fs(e['timestamp']) for e in ec if e['abilityGameID']==1234233 and e['type']=='cast'];print('bellows',b,'supplies',s)
    if not s:
        s=[fs(e['timestamp']) for e in r.events('DamageTaken','Friendlies',None,None,check=False) if e.get('abilityGameID')==1234734];print('throws',s)
    if not s: continue
    a,z=min(b+s)-10,max(b+s)+25;_,ab=r.master()
    D={22812:'Barkskin',61336:'SurvInst',22842:'FrenzReg',5487:'Bear',768:'Cat',8936:'Regrowth',108238:'Renewal',5215:'Prowl',6262:'HS',132158:'NS',271884:'pot',77761:'Stamp',106898:'Stamp',319454:'HotW',2782:'RemCorr'}
    for e in r.events('Casts','Friendlies',a,z,check=False):
        if e['sourceID']==f and e['type']=='cast' and (e['abilityGameID'] in D or 'otion' in ab.get(e['abilityGameID'],'') or 'tone' in ab.get(e['abilityGameID'],'')): t=fs(e['timestamp']);ss=max((x for x in s if x<=t),default=None);bb=min((x for x in b if x>=t),default=None);print(f"  {t-a-10:6.1f} {D.get(e['abilityGameID'],ab.get(e['abilityGameID']))} supplies+{t-ss if ss else -1:.1f} bellow-{bb-t if bb else -1:.1f} target {pl.get(e.get('targetID'),{}).get('spec')}")
    H=C.Counter()
    for e in r.events('DamageTaken','Friendlies',a,z,check=False):
        if e['type']=='damage' and e['targetID']==f: H[e['abilityGameID'],ab.get(e['abilityGameID'])]+=e.get('amount',0)
    print(H.most_common(8))
    # buffs up at each throw and bellow hit
    for e in r.events('DamageTaken','Friendlies',a,z,check=False):
        if e['type']=='damage' and e['targetID']==f and e['abilityGameID'] in(1234734,1234681,1235125) and not e.get('tick'): bf=set(map(int,filter(None,(e.get('buffs')or'').split('.'))));print(f"  hit {e['abilityGameID']} at {fs(e['timestamp'])-a-10:.1f} amt {e.get('amount',0)/1041414:.2f} abs {e.get('absorbed',0)/1041414:.2f} hp {e.get('hitPoints',0)/1041414:.2f} buffs {sorted(ab.get(x,x) if ab.get(x) else x for x in bf if ab.get(x) in('Barkskin','Survival Instincts','Bear Form','Frenzied Regeneration','Rallying Cry','Ironfur','Spirit Link Totem','Ursine Vigor','Matted Fur','Feint') or 'Shield' in ab.get(x,''))}")
