# The Hoardmonger pull of each logged kill of the reference's group: every event of the players, per data type -> ref24.pkl.
import refs_lib as R, json, pickle
import wcl
w=wcl.GuardedWcl(R.mc.runtime_root()/'cache'/'warcraftlogs',reserve=600)
print(w.points_line())
runs=json.load(open('runs.json'))['runs']; L=[]
for r in runs:
    if isinstance(r,str):
        rec=json.load(open(f'/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/{r}.json')); wl=rec.get('wcl') or rec.get('log') or {}
        print(r,{k:(v if not isinstance(v,(list,dict)) else type(v).__name__) for k,v in rec.items()}, {k:v for k,v in wl.items() if not isinstance(v,(list,dict))} if isinstance(wl,dict) else wl)
        L.append((r,rec))
    else: L.append((r['code'],r)); print(r['code'],r['fight'],r['lv'],r['record']['pulls'][0])
out=[]
for code,r in L:
    if isinstance(r.get('wcl'),dict):
        W=r['wcl']; f=W['fight']; code=W['report']; start=W['fight_start_ms']-W['report_start_ms']; lv=r['mythic_level']
        p=[x for x in r['pulls'] if x.get('wow_encounter_id')==3207 or 'Hoardmonger' in str(x.get('boss'))]
        if not p: print('no pull',code,r['pulls'][0]); continue
        p=p[0]
    else: f=r['fight']; start=r['start']; lv=r['lv']; p=r['record']['pulls'][0]
    if lv<24: continue
    a=start+int(p['fight_start_s']*1000); b=start+int(p['fight_end_s']*1000)
    act=w.query('{ reportData { report(code: "%s") { playerDetails(fightIDs: [%d]) masterData { actors { id gameID name type subType petOwner } } } } }'%(code,f))['reportData']['report']
    spec={x['id']:x['specs'][0]['spec'] for l in act['playerDetails']['data']['playerDetails'].values() for x in l if x.get('specs')}
    ev={}
    for dt,h in (('Debuffs','Friendlies'),('DamageTaken','Friendlies'),('Healing','Friendlies'),('Casts','Friendlies'),('Dispels','Friendlies'),('Buffs','Friendlies'),('Casts','Enemies'),('Deaths','Friendlies')):
        s=a-30000; E=[]
        while s and s<b+3000:
            e=w.query('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, includeResources: true) { data nextPageTimestamp } } } }'%(code,dt,h,f,s,b+3000))['reportData']['report']['events']
            E+=e['data']; s=e.get('nextPageTimestamp')
        ev[dt+'/'+h[0]]=E
    out.append(dict(code=code,fight=f,lv=lv,a=a,b=b,spec=spec,actors={x['id']:x for x in act['masterData']['actors']},ev=ev))
    print(lv,code,f,(b-a)/1000,spec,{k:len(v) for k,v in ev.items()},flush=True)
pickle.dump(out,open('ref24.pkl','wb')); print(w.points_line())
