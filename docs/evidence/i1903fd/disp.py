"""Enrage dispels of Mother's Wrath 1238053 (and Bestial Wrath) in the 54 logged keystone runs. Warcraft Logs response cache."""
import sys,json,collections
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); import wcl
w=wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
C=json.load(open('/tmp/i1903fd/ci-all.json')); C.sort(key=lambda x:(x[0]!=24,-x[0]))
tot=collections.Counter()
for l,c,f,I in C:
    if l<14: continue
    q='{ reportData { report(code: "%s") { masterData { actors { id type subType name } } fights(fightIDs: [%d]) { startTime endTime } events(dataType: Dispels, fightIDs: [%d], limit: 10000) { data nextPageTimestamp } } } }'%(c,f,f)
    r=w.query(q)['reportData']['report']; A={a['id']:a for a in r['masterData']['actors']}
    d=[(e['abilityGameID'],e.get('extraAbilityGameID'),A[e['sourceID']]['subType'],round((e['timestamp']-r['fights'][0]['startTime'])/1000)) for e in r['events']['data'] if e['type']=='dispel']
    m=[x for x in d if x[1] in(1238053,1246860,1246865)]
    print(l,c,sorted({A[i['sourceID']]['subType'] for i in I}),'wrath dispels',collections.Counter((x[0],x[1],x[2]) for x in m).most_common(4))
print(w.points_line())
