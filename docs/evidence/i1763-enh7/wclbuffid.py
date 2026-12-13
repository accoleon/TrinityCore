"""Warcraft Logs events of one source for one ability: Buffs (applied auras) or Summons. args: code fight src abilityID dataType out"""
import sys, json
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
from wcl import Wcl
from pathlib import Path
w = Wcl(Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
code, fight, src, ab, dt = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
f = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { id startTime endTime } } } }' % (code, fight))
fr = f['reportData']['report']['fights'][0]
start, end = fr['startTime'], fr['endTime']
evs = []
while start is not None:
    abf = (', abilityID: %d' % ab) if ab else ''
    q = '{ reportData { report(code: "%s") { events(fightIDs: [%d], sourceID: %d, dataType: %s%s, startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }' % (code, fight, src, dt, abf, start, end)
    r = w.query(q)['reportData']['report']['events']
    evs += r['data']; start = r['nextPageTimestamp']
json.dump(evs, open(sys.argv[6], 'w'))
print(len(evs))
