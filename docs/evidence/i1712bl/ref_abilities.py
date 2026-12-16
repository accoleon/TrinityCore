import sys, json, os
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl as wcllib
from pathlib import Path
rt = os.environ.get('RUNTIME_ROOT', '/home/accoleon/wowmidnight-runtime')
w = wcllib.GuardedWcl(Path(rt)/'cache'/'warcraftlogs', reserve=40)
code, fid = 'vNkXcCVTYx2p8BZD', 1
d = json.load(open('/home/accoleon/wowmidnight/docs/reference/wcl/3421-raid-finder-twin-fangs.json'))
dur = d['duration_s']
for p in d['players']:
    if p['spec'] not in ('Hunter-BeastMastery', 'Priest-Shadow'): continue
    a = p['actor_id']
    for dt in sys.argv[1:]:
        q = '{ reportData { report(code: "%s") { table(dataType: %s, fightIDs: [%d], sourceID: %d) } } }' % (code, dt, fid, a)
        t = w.query(q)['reportData']['report']['table']['data']
        print('==', p['name'], dt, 'totalTime', t.get('totalTime'))
        if dt == 'DamageDone':
            for e in sorted(t['entries'], key=lambda e: -e['total']):
                print('  %8s %-30s %10d %6.1f k/s hits %4s crit %4s uses %s pet %s' % (e['guid'], e['name'], e['total'], e['total']/dur/1000,
                      e.get('hitCount'), e.get('critHitCount'), e.get('uses'), [ (x.get('name'), x.get('total')) for x in e.get('pets', [])][:3] if e.get('pets') else ''))
        elif dt == 'Buffs':
            for e in sorted(t['auras'], key=lambda e: -e['totalUptime']):
                print('  %8s %-30s uses %4s uptime %5.1f%%' % (e['guid'], e['name'], e['totalUses'], 100*e['totalUptime']/t['totalTime']))
        else:
            print(json.dumps(t)[:3000])
