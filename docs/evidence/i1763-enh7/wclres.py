import sys, json, os
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
from wcl import Wcl
from pathlib import Path
w = Wcl(Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
code, fight, src = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
f = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { id startTime endTime } } } }' % (code, fight))
fr = f['reportData']['report']['fights'][0]
start, end = fr['startTime'], fr['endTime']
evs = []
while start is not None:
    q = '{ reportData { report(code: "%s") { events(fightIDs: [%d], sourceID: %d, dataType: DamageDone, includeResources: true, startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }' % (code, fight, src, start, end)
    r = w.query(q)['reportData']['report']['events']
    evs += r['data']; start = r['nextPageTimestamp']
json.dump(evs, open(sys.argv[4], 'w'))
print(len(evs))
