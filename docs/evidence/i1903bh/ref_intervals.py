#!/usr/bin/env python3
"""Per creature ability of the Den trash before The Hoardmonger (retail runs): the first cast after the creature's first event
and the interval between one creature's consecutive cast starts (begincast, else cast), median and quartiles, and the share
of begun casts that went off. Usage: ref_intervals.py SPELL[,SPELL...] RUN_ID [RUN_ID...]"""
import json
import os
import statistics
import sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl  # noqa: E402
REF = Path('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk')
w = wcl.Wcl(Path(os.environ.get('RUNTIME_ROOT', '/home/accoleon/wowmidnight-runtime')) / 'cache' / 'warcraftlogs')
spells = [int(x) for x in sys.argv[1].split(',')]


def ev(code, fight, start, end, dt, host, expr=None):
    out = []
    while True:
        f = (', filterExpression: "%s"' % expr) if expr else ''
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d%s, '
             'limit: 10000) { data nextPageTimestamp } } } }' % (code, dt, host, fight, start, end, f))
        e = w.query(q)['reportData']['report']['events']
        out += e['data']
        start = e.get('nextPageTimestamp')
        if not start:
            return out


gaps, firsts, began, went = defaultdict(list), defaultdict(list), defaultdict(int), defaultdict(int)
for rid in sys.argv[2:]:
    d = json.loads((REF / f'{rid}.json').read_text())
    wc = d['wcl']
    fs = wc['fight_start_ms'] - wc['report_start_ms']
    hoard = next(p for p in d['pulls'] if p['boss'] == 'The Hoardmonger')
    end = fs + int(hoard['fight_start_s'] * 1000)
    casts = ev(wc['report'], wc['fight'], fs, end, 'Casts', 'Enemies')
    taken = ev(wc['report'], wc['fight'], fs, end, 'DamageDone', 'Friendlies')
    first_seen = {}
    for e in taken + casts:
        for k, ik in (('targetID', 'targetInstance'), ('sourceID', 'sourceInstance')):
            if e.get(k) is not None:
                key = (e[k], e.get(ik, 0))
                first_seen[key] = min(first_seen.get(key, e['timestamp']), e['timestamp'])
    starts = defaultdict(list)
    for e in casts:
        sp = e['abilityGameID']
        if sp not in spells:
            continue
        key = (e.get('sourceID'), e.get('sourceInstance', 0))
        if e['type'] == 'begincast':
            began[sp] += 1
            starts[(sp, key)].append(e['timestamp'])
        elif e['type'] == 'cast':
            went[sp] += 1
            if not any(abs(e['timestamp'] - t) < 8000 and t <= e['timestamp'] for t in starts[(sp, key)][-1:]):
                starts[(sp, key)].append(e['timestamp'])
    for (sp, key), ts in starts.items():
        ts.sort()
        firsts[sp].append((ts[0] - first_seen.get(key, ts[0])) / 1000)
        gaps[sp] += [(b - a) / 1000 for a, b in zip(ts, ts[1:]) if b - a < 60000]


def q(v):
    if not v:
        return '-'
    v = sorted(v)
    return "%.1f [%.1f-%.1f] n %d" % (statistics.median(v), v[len(v) // 4], v[(3 * len(v)) // 4], len(v))


for sp in spells:
    print("%8d first %-26s interval %-26s begun %d went off %d" % (sp, q(firsts[sp]), q(gaps[sp]), began[sp], went[sp]))
