# the damage of Glacial Tomb 1241464 on each logged member of a wave: ticks, share of its health, its lowest health meanwhile, and who healed it. usage: logtombdamage.py
import sys,importlib.util,importlib.machinery,json,glob,collections as C,statistics as S
sys.argv=['x']; W='/home/accoleon/wowmidnight/'
sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
T=C.defaultdict(list); H=C.Counter(); TICK=C.defaultdict(list); SP=C.Counter()
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    d=json.load(open(f))
    if d['run_id'] not in(24953478,23351536,24460440,23320902,26968381,27677950): continue
    r=mc.resolve_ref(str(d['run_id']),cache); act,ab=r.master(); pl=r.players()
    dt=[e for e in r.events('DamageTaken','Friendlies',check=False) if e.get('abilityGameID')==1241464 and e.get('type')=='damage' and e['targetID'] in pl]
    try: he=[e for e in r.events('Healing','Friendlies',check=False) if e.get('type')=='heal' and e.get('targetID') in pl]
    except BaseException as e: he=[]; print('no healing events',str(e)[:80])
    by=C.defaultdict(list)
    for e in dt:
        L=by[e['targetID']]; t=r.fs(e['timestamp'])
        if L and t-L[-1][-1][0]<4.5: L[-1].append((t,e))
        else: L.append([(t,e)])
    for g,L in by.items():
        p=pl[g]
        for w in L:
            am=sum(e.get('amount',0) for _,e in w); mx=max((e.get('maxHitPoints') or 0) for _,e in w) or None; lo=min(((e.get('hitPoints') or 0) for _,e in w if e.get('maxHitPoints')),default=None)
            hs=[e for e in he if e['targetID']==g and w[0][0]-.5<=r.fs(e['timestamp'])<=w[-1][0]+1]
            for e in hs: H['self' if e.get('sourceID')==g else pl[e['sourceID']]['role'] if e.get('sourceID') in pl else 'other']+=e.get('amount',0); SP[(ab.get(e['abilityGameID']) or {}).get('name') if isinstance(ab.get(e['abilityGameID']),dict) else ab.get(e['abilityGameID'])]+=e.get('amount',0)
            T[p['role']].append((len(w),round(100*am/mx) if mx else None,lo and mx and round(100*lo/mx),round(sum(e.get('amount',0) for e in hs)/mx*100) if mx else None))
            for a,b in zip(w,w[1:]): TICK['gap'].append(round(b[0]-a[0],1))
            for _,e in w:
                if mx: TICK[p['role']].append(100*(e.get('amount',0)+e.get('absorbed',0))/mx)
    print(d['run_id'],'ticks',len(dt),'heals',len(he))
for k,v in T.items(): print(k,'tombs',len(v),'ticks median',S.median(x[0] for x in v),'most',max(x[0] for x in v),'| % of health taken median',S.median([x[1] for x in v if x[1] is not None] or [-1]),'most',max([x[1] or 0 for x in v]),'| healed meanwhile median',S.median([x[3] for x in v if x[3] is not None] or [-1]),'| lowest health',sorted(x[2] for x in v if x[2] is not None)[:8])
print({k:round(S.median(v),1) for k,v in TICK.items()}); t=sum(H.values()) or 1; print('healed by',{k:f"{100*v/t:.0f}%" for k,v in H.items()}); print([(k,f"{100*v/t:.0f}%") for k,v in SP.most_common(14)])
