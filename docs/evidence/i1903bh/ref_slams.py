#!/usr/bin/env python3
"""Earthshatter Slam (1234021) and Bonespike Slam (1235129) in The Hoardmonger's pull of each pooled retail run: cast times
(s from the pull), damage hits per cast with the hit players' roles, and Bonespiked (1235405) hits.
Usage: ref_slams.py [RUN_ID...] (default every docs/reference/mplus/den-of-nalorakk/*.json)"""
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


tot = dict(casts=0, hits=0, tank=0)
runs = sys.argv[1:] or sorted(p.stem for p in REF.glob('*.json'))
for rid in runs:
    d = json.loads((REF / f'{rid}.json').read_text())
    wc = d.get('wcl') or {}
    hoard = next((p for p in d['pulls'] if p['boss'] == 'The Hoardmonger' and p.get('is_success')), None)
    if not wc.get('report') or not hoard:
        continue
    fs = wc['fight_start_ms'] - wc['report_start_ms']
    a, b = fs + int(hoard['fight_start_s'] * 1000), fs + int(hoard['fight_end_s'] * 1000)
    q = '{ reportData { report(code: "%s") { masterData { actors(type: "Player") { id name } } playerDetails(fightIDs: [%d]) } } }' % (wc['report'], wc['fight'])
    r = w.query(q)['reportData']['report']
    role = {}
    for rname, lst in (r['playerDetails'].get('data', {}).get('playerDetails') or {}).items():
        for p in lst:
            role[p['id']] = rname[:-1] if rname.endswith('s') else rname
    es = ev(wc['report'], wc['fight'], a, b, 'All', 'Friendlies', 'ability.id in (1234021, 1235129, 1235405)')
    es += ev(wc['report'], wc['fight'], a, b, 'Casts', 'Enemies', 'ability.id in (1234021, 1235129)')
    rel = lambda e: round((e['timestamp'] - a) / 1000.0, 1)  # noqa: E731
    casts = sorted((rel(e), e['abilityGameID']) for e in es if e['type'] == 'cast' and e['abilityGameID'] in (1234021, 1235129))
    hits = [(rel(e), e['abilityGameID'], role.get(e.get('targetID'), '?')) for e in es if e['type'] == 'damage' and e['abilityGameID'] in (1234021, 1235129)]
    spiked = sum(1 for e in es if e['type'] == 'damage' and e['abilityGameID'] == 1235405)
    tot['casts'] += len(casts)
    tot['hits'] += len(hits)
    tot['tank'] += sum(1 for h in hits if h[2] == 'tank')
    print("%9s +%-2d casts %-48s hits %-40s Bonespiked hits %d" % (rid, d['mythic_level'], casts, hits, spiked))
print("pooled: %d slam casts, %d hits (%d on the tank), %.2f hits per cast" % (tot['casts'], tot['hits'], tot['tank'], tot['hits'] / max(tot['casts'], 1)))
