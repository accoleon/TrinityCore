#!/usr/bin/env python3
"""Rotten Mushroom outcomes in The Hoardmonger's pull of each pooled retail run: Spoiled Supplies casts (1234233), Toxic Spores
applications (1234846, a mushroom stepped on or a burst), Putrid Burst hits (1245593), Resourceful Measures at the Mushroom Pile
(1235076). Usage: ref_mushrooms.py [RUN_ID...] (default every docs/reference/mplus/den-of-nalorakk/*.json)"""
import json
import os
import sys
from pathlib import Path
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl  # noqa: E402
REF = Path('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk')
w = wcl.Wcl(Path(os.environ.get('RUNTIME_ROOT', '/home/accoleon/wowmidnight-runtime')) / 'cache' / 'warcraftlogs')


def ev(code, fight, start, end, dt, host, expr):
    out = []
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, '
             'filterExpression: "%s", limit: 10000) { data nextPageTimestamp } } } }' % (code, dt, host, fight, start, end, expr))
        e = w.query(q)['reportData']['report']['events']
        out += e['data']
        start = e.get('nextPageTimestamp')
        if not start:
            return out


runs = sys.argv[1:] or sorted(p.stem for p in REF.glob('*.json'))
print("%9s %4s %6s  %-24s %-40s %-30s %s" % ("run", "key", "len s", "Spoiled casts (s)", "Toxic Spores applied (s)", "Putrid Burst hits (s)", "Mushroom pile (s)"))
for rid in runs:
    d = json.loads((REF / f'{rid}.json').read_text())
    wc = d.get('wcl') or {}
    if not wc.get('report'):
        continue
    hoard = next((p for p in d['pulls'] if p['boss'] == 'The Hoardmonger' and p.get('is_success')), None)
    if not hoard:
        continue
    fs = wc['fight_start_ms'] - wc['report_start_ms']
    a, b = fs + int(hoard['fight_start_s'] * 1000), fs + int(hoard['fight_end_s'] * 1000)
    try:
        es = ev(wc['report'], wc['fight'], a, b, 'All', 'Friendlies', 'ability.id in (1234233, 1234846, 1245593, 1235076)')
        es += ev(wc['report'], wc['fight'], a, b, 'All', 'Enemies', 'ability.id in (1234233, 1235076)')
    except Exception as x:  # noqa: BLE001
        print(rid, 'error', x)
        continue
    rel = lambda e: round((e['timestamp'] - a) / 1000.0, 1)  # noqa: E731
    sp = sorted({rel(e) for e in es if e['abilityGameID'] == 1234233 and e['type'] in ('cast', 'begincast')})
    ts = [rel(e) for e in es if e['abilityGameID'] == 1234846 and e['type'] in ('applydebuff', 'applydebuffstack')]
    pb = [rel(e) for e in es if e['abilityGameID'] == 1245593 and e['type'] == 'damage']
    mp = sorted({rel(e) for e in es if e['abilityGameID'] == 1235076 and e['type'] == 'cast'})
    print("%9s %4d %6.1f  %-24s %-40s %-30s %s" % (rid, d['mythic_level'], (b - a) / 1000, sp, f"{len(ts)} {sorted(ts)[:12]}", f"{len(pb)} {pb[:8]}", mp))
