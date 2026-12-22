import sys,json,collections,statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
S='/home/accoleon/wowmidnight-runtime/evidence/i1903eb/scratch'
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); out=[]
def allev(code,f,typ,a,b,extra=''):
    ev=[];at=a
    while at:
        p=w.query('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000 %s) { data nextPageTimestamp } } } }'%(code,typ,f,at,b,extra))['reportData']['report']['events'];ev+=p['data'];at=p['nextPageTimestamp']
    return ev
for k in json.load(open(S+'/rb.json'))['kills']:
    code,f=k['report'],int(k['fight']); start=wcl.boss_window(w,code,f,wcl.boss_of(3207)[0])[0]
    r=w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } masterData { actors { id name type subType } abilities { gameID name } } } } }'%(code,f))['reportData']['report']
    ab={a['gameID']:a['name'] for a in r['masterData']['abilities']}; ac={a['id']:a for a in r['masterData']['actors']}
    info=w.query('{ reportData { report(code: "%s") { events(dataType: CombatantInfo, fightIDs: [%d], limit: 100) { data } } } }'%(code,f))['reportData']['report']['events']['data']
    ci={c['sourceID']:c for c in info}
    dt=allev(code,f,'DamageTaken',start,start+100000,', includeResources: true')
    hl=allev(code,f,'Healing',start,start+100000); 
    out.append(dict(code=code,fight=f,start=start,ab=ab,ac={i:(a['type'],a['subType']) for i,a in ac.items()},ci=ci,dt=dt,hl=hl,bellow=[c['t_s'] for c in k['events'] if c['type']=='cast' and c['ability']==1234681]))
json.dump(out,open(S+'/ref.json','w')); print(w.points_line(),len(out))
