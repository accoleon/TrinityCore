#!/usr/bin/env python3
"""Orb of Ascendance spawn cadence in a retail Ascendant run: the Cosmic Ascension 461904 begincasts of each wave (one per orb,
cast as the orb appears), as offsets from the wave's first. Usage: ref_orb_waves.py RUN_ID"""
import json
import os
import sys
from pathlib import Path
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl  # noqa: E402
REF = Path('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk')
w = wcl.Wcl(Path(os.environ.get('RUNTIME_ROOT', '/home/accoleon/wowmidnight-runtime')) / 'cache' / 'warcraftlogs')
d = json.loads((REF / f'{sys.argv[1]}.json').read_text())
wc = d['wcl']
fs = wc['fight_start_ms'] - wc['report_start_ms']
out, start = [], fs
while start:
    q = ('{ reportData { report(code: "%s") { events(dataType: Casts, hostilityType: Enemies, fightIDs: [%d], startTime: %d, endTime: %d, '
         'abilityID: 461904, limit: 10000) { data nextPageTimestamp } } } }' % (wc['report'], wc['fight'], start, fs + 10**8))
    e = w.query(q)['reportData']['report']['events']
    out += e['data']
    start = e.get('nextPageTimestamp')
begins = sorted(e['timestamp'] for e in out if e['type'] == 'begincast')
waves = []
for t in begins:
    if not waves or t - waves[-1][0] > 15000:
        waves.append([t])
    else:
        waves[-1].append(t)
for wv in waves:
    offs = [(t - wv[0]) / 1000 for t in wv]
    print(f"wave at {(wv[0] - fs) / 1000:7.1f} s: {len(wv):>2} orbs, offsets " + " ".join(f"{o:.1f}" for o in offs))

# Unstable Power 461895 removals per wave and the party's casts just before them (which stop removed the wave).
out, start = [], fs
while start:
    q = ('{ reportData { report(code: "%s") { events(dataType: Buffs, hostilityType: Enemies, fightIDs: [%d], startTime: %d, endTime: %d, '
         'abilityID: 461895, limit: 10000) { data nextPageTimestamp } } } }' % (wc['report'], wc['fight'], start, fs + 10**8))
    e = w.query(q)['reportData']['report']['events']
    out += e['data']
    start = e.get('nextPageTimestamp')
rem = sorted(e['timestamp'] for e in out if e['type'] == 'removebuff')
for wv in waves:
    r = [(t - wv[0]) / 1000 for t in rem if wv[0] <= t <= wv[0] + 15000]
    print(f"wave at {(wv[0] - fs) / 1000:7.1f} s: Unstable Power removed at offsets " + " ".join(f"{o:.1f}" for o in r))
