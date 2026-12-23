import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import refs_lib as R, json, pickle, wcl
mc=R.mc
w=wcl.GuardedWcl(mc.runtime_root()/'cache'/'warcraftlogs',reserve=600)
print(w.points_line(),flush=True)
runs=json.load(open('runs.json'))['runs']
for r in runs:
    if isinstance(r,str):
        rec=json.load(open(f'/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/{r}.json')); W=rec['wcl']
        r=dict(lv=rec['mythic_level'],code=W['report'],fight=W['fight'],start=W['fight_start_ms']-W['report_start_ms'],end=W['fight_end_ms']-W['report_start_ms'],record=dict(pulls=rec['pulls']))
    code,f,a,b=r['code'],r['fight'],r['start'],r['end']
    act=w.query('{ reportData { report(code: "%s") { playerDetails(fightIDs: [%d]) masterData { actors { id gameID name type subType petOwner } } } } }'%(code,f))['reportData']['report']
    spec={x['id']:x['specs'][0]['spec'] for l in act['playerDetails']['data']['playerDetails'].values() for x in l if x.get('specs')}
    ev={}
    for dt,h in (('Casts','Friendlies'),('DamageTaken','Friendlies'),('Buffs','Friendlies'),('DamageDone','Friendlies'),('Deaths','Enemies'),('Healing','Friendlies')):
        s=a;E=[]
        flt=''
        if dt in('Buffs','Healing'): flt=', targetID: %d'%[k for k,v in spec.items() if v=='Blood'][0]
        while s and s<b:
            e=w.query('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, includeResources: true%s) { data nextPageTimestamp } } } }'%(code,dt,h,f,s,b,flt))['reportData']['report']['events']
            E+=e['data']; s=e.get('nextPageTimestamp')
        ev[dt]=E
    pickle.dump(dict(code=code,fight=f,lv=r['lv'],a=a,b=b,spec=spec,rec=r['record'],actors={x['id']:x for x in act['masterData']['actors']},ev=ev),open(f'log-{code}.pkl','wb'))
    print(r['lv'],code,(b-a)/1000,spec,{k:len(v) for k,v in ev.items()},w.points_line(),flush=True)
