import json, pathlib, sys
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
code, fight, actor = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs')
r = c.query('{ reportData { report(code: "%s") { table(dataType: Healing, fightIDs: [%d], sourceID: %d) } } }' % (code, fight, actor))
t = (r.get('data') or r)['reportData']['report']['table']['data']
dur = t['totalTime']/1000
tot=0
for e in sorted(t['entries'], key=lambda e: -(e['total']+e.get('overheal',0))):
    raw = e['total']+e.get('overheal',0); tot+=raw
    print(f"{e['guid']:>8} {e['name'][:24]:24} raw {raw/dur/1000:7.1f} k/s  eff {e['total']/dur/1000:6.1f}  hits {e.get('hitCount',0):4} casts {e.get('uses',0):3} tgts {len(e.get('targets',[]) or [])}")
print('total raw', tot/dur/1000)
