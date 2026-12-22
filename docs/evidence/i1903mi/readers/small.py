"""small.py CODE FIGHT...: every Druid's Moonfire damage and talents (entries) of a fight."""
import sys,json,time
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
import wcl
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
a=sys.argv[1:]
for code,fight in zip(a[::2],a[1::2]):
    f=w.query('{reportData{report(code:"%s"){fights(fightIDs:[%s]){startTime endTime} playerDetails(fightIDs:[%s],includeCombatantInfo:true)}}}'%(code,fight,fight))['reportData']['report']
    s,e=f['fights'][0]['startTime'],f['fights'][0]['endTime']
    for k in f['playerDetails']['data']['playerDetails'].values():
        for p in k:
            if p['type']!='Druid': continue
            sp=[x if isinstance(x,str) else x['spec'] for x in p['specs']]
            ev=[];t=s
            while t is not None:
                r=w.query('{reportData{report(code:"%s"){events(fightIDs:[%s],dataType:DamageDone,sourceID:%d,abilityID:164812,startTime:%s,endTime:%s,limit:10000){data nextPageTimestamp}}}}'%(code,fight,p['id'],t,e))['reportData']['report']['events']
                ev+=r['data'];t=r['nextPageTimestamp']
            ci=p.get('combatantInfo') or {}
            tal=[(x['id'],x.get('rank')) for x in (ci.get('talentTree') or [])] if isinstance(ci,dict) else []
            json.dump({'spec':sp,'ev':ev,'tal':tal},open('sm-%s-%s-%d.json'%(code,fight,p['id']),'w')); print(code,fight,sp,len(ev),len(tal))
print(w.points_line())
