#!/usr/bin/env python3
"""Raw (effective + overheal) healing per second by ability of one reference player from the Warcraft Logs Healing table.
usage: refheal.py REPORT FIGHT ACTOR_ID [offline]"""
import pathlib, sys
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
rep, fight, actor = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs', offline=len(sys.argv) > 4)
r = c.query('{ reportData { report(code: "%s") { table(dataType: Healing, fightIDs: [%d], sourceID: %d) } } }' % (rep, fight, actor))
t = (r.get('data') or r)['reportData']['report']['table']['data']
dur = t['totalTime'] / 1000
print('reference %s#%d actor %d, %.1f s' % (rep, fight, actor, dur))
print('%-9s %-30s %8s %8s %6s %6s %5s' % ('id', 'ability', 'raw_k/s', 'eff_k/s', 'ovh%', 'hits', 'casts'))
tr = te = 0
for e in sorted(t['entries'], key=lambda e: -(e['total'] + e.get('overheal', 0))):
    raw = e['total'] + e.get('overheal', 0); tr += raw; te += e['total']
    print('%-9d %-30s %8.1f %8.1f %6.0f %6d %5s' % (e['guid'], e['name'][:30], raw / dur / 1000, e['total'] / dur / 1000, 100 * e.get('overheal', 0) / max(1, raw), e.get('hitCount', 0), e.get('uses', '')))
print('TOTAL raw %.1f k/s eff %.1f k/s overheal %.0f%%' % (tr / dur / 1000, te / dur / 1000, 100 * (1 - te / tr)))
