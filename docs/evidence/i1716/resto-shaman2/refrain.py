#!/usr/bin/env python3
"""Healing Rain 73921 heal events of the reference shaman: ticks (distinct timestamps), hits per tick, tick interval, raw per hit.
usage: refrain.py REPORT FIGHT ACTOR_ID [ABILITY]"""
import pathlib, sys, statistics as st
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl as wcllib
rep, fight, actor = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
ab = int(sys.argv[4]) if len(sys.argv) > 4 else 73921
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs')
f = (c.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (rep, fight)).get('data') or {})
f = (f or c.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (rep, fight)))
f = (f.get('data') or f)['reportData']['report']['fights'][0]
ev, start = [], f['startTime']
while start is not None:
    r = c.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], sourceID: %d, dataType: Healing, abilityID: %d, startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }' % (rep, fight, actor, ab, start, f['endTime']))
    e = (r.get('data') or r)['reportData']['report']['events']
    ev += e['data']; start = e['nextPageTimestamp']
heals = [e for e in ev if e['type'] == 'heal']
ts = sorted({e['timestamp'] for e in heals})
gaps = [b - a for a, b in zip(ts, ts[1:]) if b - a < 5000]
print('ability %d: %d hits, %d distinct ticks, hits/tick %.2f, median tick gap %s ms' % (ab, len(heals), len(ts), len(heals) / max(1, len(ts)), st.median(gaps) if gaps else '-'))
raw = [e.get('amount', 0) + e.get('overheal', 0) + e.get('absorbed', 0) for e in heals]
print('raw per hit median %d mean %d; overheal %.0f%%; first %.1f s last %.1f s' % (st.median(raw), st.mean(raw), 100 * sum(e.get('overheal', 0) for e in heals) / sum(raw), (ts[0] - f['startTime']) / 1000, (ts[-1] - f['startTime']) / 1000))
from collections import Counter
print('hits per tick histogram', sorted(Counter(Counter(e['timestamp'] for e in heals).values()).items()))
if '-v' in sys.argv or True:
    cnt = Counter(e['timestamp'] for e in heals)
    print(' '.join('%.1f:%d' % ((t - f['startTime']) / 1000, cnt[t]) for t in ts))
