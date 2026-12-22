"""Which hits heal through Vital Flame 1262659 (heal 1263408): logged hits with a heal of half their damage within 120 ms.  usage: vital_flame_ref.py wcl-talents.json"""
import json, sys, bisect, collections as C
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0, '/home/accoleon/wowmidnight/tools')
import wcl
w = wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=100); R = C.defaultdict(lambda: [0, 0])
for r in json.load(open(sys.argv[1])):
    if not {1262659, 1262017} <= set(r['talents']): continue
    me = r['ev']['casts'][0]['sourceID']; f = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (r['code'], r['fight']))["reportData"]["report"]["fights"][0]
    e = w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: Healing, sourceID: %d, startTime: %s, endTime: %s, limit: 10000, filterExpression: "ability.id = 1263408") { data } } } }' % (r['code'], r['fight'], me, f['startTime'], f['endTime']))["reportData"]["report"]["events"]["data"]
    h = sorted((x['timestamp'], x.get('amount', 0) + x.get('overheal', 0)) for x in e if x['type'] == 'heal'); T = [x[0] for x in h]
    if not h: continue
    for x in r['ev']['dmg']:
        if x['abilityGameID'] not in (1262159, 388867, 325153, 115181, 451250) or not x.get('amount') or x['timestamp'] > T[-1]: continue
        t = x['timestamp']; a = x['amount'] + x.get('absorbed', 0); near = h[bisect.bisect_left(T, t - 5):bisect.bisect_right(T, t + 120)]
        R[x['abilityGameID']][0] += 1; R[x['abilityGameID']][1] += any(abs(b / a - .5) < .02 for _, b in near)
print('hits, with a heal of half', {k: tuple(v) for k, v in R.items()}); print(w.points_line())
