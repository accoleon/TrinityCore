import sys, json
from pathlib import Path
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl as wcllib
w = wcllib.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=40)
code, fid = sys.argv[1], int(sys.argv[2])
rep = w.query('{ reportData { report(code: "%s") { code title startTime endTime zone { id } fights { id encounterID name difficulty kill startTime endTime size fightPercentage bossPercentage gameZone { id } } } } }' % code)['reportData']['report']
f = [x for x in rep['fights'] if x['id'] == fid][0]
s = f['startTime']
def tab(a, b):
    d = w.query('{ reportData { report(code: "%s") { table(dataType: DamageDone, fightIDs: [%d], startTime: %d, endTime: %d) } } }' % (code, fid, s + int(a*1000), s + int(b*1000)))
    return {x['id']: x for x in d['reportData']['report']['table']['data']['entries']}
spans = [tuple(float(v) for v in x.split('-')) for x in sys.argv[3:]]
tabs = [tab(a, b) for a, b in spans]
ids = sorted(tabs[0], key=lambda i: -tabs[0][i]['total'])
print('%-24s ' % 'player' + ' '.join('%14s' % ('%g-%g k/s' % sp) for sp in spans))
for i in ids:
    e = tabs[0][i]
    print('%-24s ' % ('%s#%d' % (e['icon'], i)) + ' '.join('%14.0f' % (t.get(i, {}).get('total', 0) / (b - a) / 1000) for t, (a, b) in zip(tabs, spans)))
