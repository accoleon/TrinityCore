#!/usr/bin/env python3
"""Damage the party took from The Hoardmonger's abilities in a reference fight window, per ability: amount (with absorbed),
hits, casts. Usage: ref_ability_damage.py CODE FIGHT FIGHT_START_MS FROM_S TO_S"""
import os
import sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl  # noqa: E402
w = wcl.Wcl(Path(os.environ.get('RUNTIME_ROOT', '/home/accoleon/wowmidnight-runtime')) / 'cache' / 'warcraftlogs')
code, fight, fs, a, b = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])


def ev(dt, host, expr):
    out, start = [], fs + int(a * 1000)
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, '
             'filterExpression: "%s", limit: 10000) { data nextPageTimestamp } } } }' % (code, dt, host, fight, start, fs + int(b * 1000), expr))
        e = w.query(q)['reportData']['report']['events']
        out += e['data']
        start = e.get('nextPageTimestamp')
        if not start:
            return out


dmg = ev('DamageTaken', 'Friendlies', 'source.name = \\"The Hoardmonger\\"')
casts = ev('Casts', 'Enemies', 'source.name = \\"The Hoardmonger\\"')
tot = defaultdict(lambda: [0, 0, 0])
for e in dmg:
    if e['type'] != 'damage':
        continue
    t = tot[e['abilityGameID']]
    t[0] += e.get('amount', 0) + e.get('absorbed', 0)
    t[1] += e.get('absorbed', 0)
    t[2] += 1
nc = defaultdict(list)
for e in casts:
    if e['type'] == 'cast':
        nc[e['abilityGameID']].append(round((e['timestamp'] - fs) / 1000.0 - a, 1))
print("window %.1f-%.1f s (%.1f s)" % (a, b, b - a))
print("%8s %12s %10s %5s  casts (s from window start)" % ("spell", "amount+abs", "absorbed", "hits"))
for k in sorted(set(tot) | set(nc), key=lambda k: -tot[k][0] if k in tot else 0):
    t = tot.get(k, [0, 0, 0])
    print("%8d %12d %10d %5d  %s" % (k, t[0], t[1], t[2], nc.get(k, [])))
