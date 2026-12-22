"""Add the damage every logged Brewmaster with one of the talents took to its events.  usage: taken_logs.py wcl-talents.json SPELL ..."""
import json, sys
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0, '/home/accoleon/wowmidnight/tools')
import wcl
w = wcl.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=100)
o = json.load(open(sys.argv[1])); want = set(map(int, sys.argv[2:]))
for r in o:
    if not want & set(r['talents']): continue
    me = r['ev']['casts'][0]['sourceID']; f = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (r['code'], r['fight']))["reportData"]["report"]["fights"][0]
    start, got = f['startTime'], []; end = min(f['endTime'], start + 600000)
    while start is not None and start < end:
        q = w.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: DamageTaken, sourceID: %d, startTime: %s, endTime: %s, limit: 10000, includeResources: true) { data nextPageTimestamp } } } }' % (r['code'], r['fight'], me, start, end))["reportData"]["report"]["events"]
        got += q['data']; start = q['nextPageTimestamp']
    r['ev']['hits'] = got; print(r['code'], len(got))
json.dump(o, open(sys.argv[1], 'w')); print(w.points_line())
