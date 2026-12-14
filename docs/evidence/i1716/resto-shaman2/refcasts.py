#!/usr/bin/env python3
"""Casts per minute by ability of one reference player from the Warcraft Logs Casts table of the reference fight.
usage: refcasts.py REPORT FIGHT ACTOR_ID [offline]"""
import pathlib, sys
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
rep, fight, actor = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs', offline=len(sys.argv) > 4)
r = c.query('{ reportData { report(code: "%s") { table(dataType: Casts, fightIDs: [%d], sourceID: %d) } } }' % (rep, fight, actor))
t = (r.get('data') or r)['reportData']['report']['table']['data']
dur = t['totalTime'] / 1000
print('reference %s#%d actor %d, %.1f s' % (rep, fight, actor, dur))
print('%-9s %-34s %6s %7s' % ('id', 'ability', 'casts', 'per_min'))
for e in sorted(t['entries'], key=lambda e: -e['total']):
    print('%-9d %-34s %6d %7.2f' % (e['guid'], e['name'], e['total'], e['total'] * 60 / dur))
