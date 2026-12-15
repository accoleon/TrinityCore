import sys, json
from pathlib import Path
ROOT = Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(ROOT / 'tools' / 'lib'))
import wcl as wcllib
w = wcllib.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=40)
code, fid = sys.argv[1], int(sys.argv[2])
rep = w.query('{ reportData { report(code: "%s") { code title startTime endTime zone { id } fights { id encounterID name difficulty kill startTime endTime size fightPercentage bossPercentage gameZone { id } } } } }' % code)['reportData']['report']
f = [x for x in rep['fights'] if x['id'] == fid][0]
s, e = f['startTime'], f['endTime']
win = 10000
out = []
t = s
while t < e:
    te = min(t + win, e)
    d = w.query('{ reportData { report(code: "%s") { table(dataType: DamageDone, fightIDs: [%d], startTime: %d, endTime: %d) } } }' % (code, fid, t, te))
    tab = d['reportData']['report']['table']['data']
    tot = sum(x.get('total', 0) for x in tab.get('entries', []))
    acts = {x['name']: x.get('activeTime', 0) for x in tab.get('entries', [])}
    out.append({'t0': (t - s) / 1000, 't1': (te - s) / 1000, 'damage': tot, 'kps': tot / ((te - t) / 1000) / 1000,
                'entries': [{'type': x.get('type'), 'icon': x.get('icon'), 'total': x.get('total'), 'activeTime': x.get('activeTime')} for x in tab.get('entries', [])]})
    t = te
json.dump({'code': code, 'fight': fid, 'duration_s': (e - s) / 1000, 'windows': out}, sys.stdout)
