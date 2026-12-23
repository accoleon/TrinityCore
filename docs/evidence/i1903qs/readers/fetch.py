import refs_lib as R, json, re, pickle
mc,wc=R.mc,R.wc
import wcl
w=wcl.GuardedWcl(mc.runtime_root()/'cache'/'warcraftlogs',reserve=600)
WANT={'Subtlety','Elemental','Blood','Holy','Arms'}
cand=[]
for lv in (24,23,25,22):
    for spec,cls in (('Blood','DeathKnight'),('Holy','Paladin')):
        q='{ worldData { encounter(id: 12825) { characterRankings(metric: dps, className: "%s", specName: "%s", bracket: %d, page: 1) } } }'%(cls,spec,lv-1)
        cr=w.query(q)["worldData"]["encounter"]["characterRankings"]
        for r in cr.get('rankings',[]):
            k=(r['report']['code'],int(r['report']['fightID']))
            if r.get('hardModeLevel')==lv: cand.append((lv,)+k)
import collections
c=collections.Counter(cand); both=[k for k,n in c.items() if n>1]
print(len(c),'both',len(both),collections.Counter(k[0] for k in both)); print(w.points_line())
runs=[]
for lv,code,f in both:
    if code in('nMqTCFLx9XH31vG6','VqtQ1w4mBkYLD68A') : continue
    if sum(1 for r in runs if r['lv']==lv)>=(5 if lv==24 else 2): continue
    try: d=w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { id startTime endTime keystoneLevel kill dungeonPulls { name encounterID startTime endTime kill } } playerDetails(fightIDs: [%d]) masterData { actors { id gameID name type subType petOwner } abilities { gameID name } } } } }'%(code,f,f))['reportData']['report']
    except wcl.WclError as e: print(code,e); continue
    pd=d['playerDetails']['data']['playerDetails']; sp={x['specs'][0]['spec'] for l in pd.values() for x in l if x.get('specs')}
    if sp!=WANT: continue
    F=d['fights'][0]; bp=[p for p in F['dungeonPulls'] or [] if p['encounterID'] in (3207,3208,3209)]
    if len(bp)!=3 or not all(p['kill'] for p in bp): print(code,'bosses',[(p['name'],p['kill']) for p in bp]); continue
    pulls=[dict(boss=p['name'],wow_encounter_id=p['encounterID'],is_success=True,fight_start_s=(p['startTime']-F['startTime'])/1000,fight_end_s=(p['endTime']-F['startTime'])/1000) for p in bp]
    for dt,h in (('Casts','Enemies'),('DamageTaken','Friendlies')):
        for p in bp:
            s=p['startTime']-1000
            while s and s<p['endTime']+1000:
                e=w.query('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }'%(code,dt,h,f,s,p['endTime']+1000))['reportData']['report']['events']
                s=e.get('nextPageTimestamp')
    runs.append(dict(lv=lv,code=code,fight=f,start=F['startTime'],end=F['endTime'],record=dict(mythic_level=lv,pulls=pulls)))
    print(lv,code,f,[round(p['fight_end_s']-p['fight_start_s']) for p in pulls])
pickle.dump(runs,open('extra.pkl','wb')); print(w.points_line())
