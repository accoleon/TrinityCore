import json,gzip,re,pickle,sys,glob
C='/home/accoleon/wowmidnight-runtime/cache/warcraftlogs/'
idx=json.load(open('/home/accoleon/wowmidnight-runtime/cache/mplus-compare/wcl-index.json'))['files']
for f in sys.argv[1:]:
    d=json.load(open(f)); w=d['wcl']; code,fi=w['report'],w['fight']; E={}
    act={}
    for n,x in idx.items():
        if f'code: "{code}"' not in x: continue
        if 'masterData' in x:
            for a in (json.load(gzip.open(C+n,'rt'))['data']['reportData']['report'].get('masterData') or {}).get('actors') or []: act[a['id']]=a
        if 'events(' not in x or f'fightIDs: [{fi}]' not in x or 'filterExpression' in x: continue
        m=re.search(r'dataType: (\w+)',x); h='Enemies' if 'hostilityType: Enemies' in x else 'Friendlies'
        if (m.group(1),h) not in {('Casts','Friendlies'),('Buffs','Friendlies'),('DamageTaken','Friendlies'),('Healing','Friendlies')}: continue
        b=E.setdefault((m.group(1),h),{})
        for e in json.load(gzip.open(C+n,'rt'))['data']['reportData']['report']['events']['data']: b[json.dumps(e,sort_keys=True)[:400]]=e
    E={k:sorted(v.values(),key=lambda e:e['timestamp']) for k,v in E.items()}
    from collections import Counter
    c=Counter(e['sourceID'] for e in E.get(('Casts','Friendlies'),[]) if e.get('abilityGameID')==119582)
    tk=c.most_common(1)
    p=f"/tmp/brw/log-{d['run_id']}.pkl"; pickle.dump(E,open(p,'wb'))
    print(p, w['fight_start_ms']-w['report_start_ms'], tk[0][0] if tk else None, d['mythic_level'], {k[0]:len(v) for k,v in E.items()})
