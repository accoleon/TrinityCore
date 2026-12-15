# Retail raid damage done by target per window: wcltargets.py CODE FIGHT T0 T1 [STEP]
import sys
from pathlib import Path
ROOT = Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(ROOT / 'tools' / 'lib'))
import wcl as wcllib
w = wcllib.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=40)
code, fid, a, b = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
step = float(sys.argv[5]) if len(sys.argv) > 5 else 10
rep = w.query('{ reportData { report(code: "%s") { fights { id startTime endTime } } } }' % code)['reportData']['report']
f = [x for x in rep['fights'] if x['id'] == fid][0]
s = f['startTime']
t = a
while t < b:
    te = t + step
    d = w.query('{ reportData { report(code: "%s") { table(dataType: DamageDone, viewBy: Target, fightIDs: [%d], startTime: %d, endTime: %d) } } }' % (code, fid, s + t * 1000, s + te * 1000))
    tab = d['reportData']['report']['table']['data']
    ents = tab.get('entries', [])
    tot = sum(x.get('total', 0) for x in ents)
    parts = ', '.join('%s %d k/s' % (x.get('name'), x.get('total', 0) / step / 1000) for x in sorted(ents, key=lambda x: -x.get('total', 0)))
    print('%5.0f-%-5.0f %6d k/s  %s' % (t, te, tot / step / 1000, parts))
    t = te
