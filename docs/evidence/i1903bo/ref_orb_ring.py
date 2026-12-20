#!/usr/bin/env python3
"""Where a retail Ascendant wave lies against the party: orbs carry no position in the log, so each wave is read at the moment
its Unstable Power 461895 is removed - the party's casts in the second before (the stop that removed it, with its caster's
position) and every player's last cast position within 4 s; prints the stop caster's distance to the tank, to the party's
centroid and to each player. The one Cosmic Ascension 461904 that finished carries its orb's position. Usage:
ref_orb_ring.py RUN_ID"""
import json
import math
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
fe = fs + 10**8


def events(kind, hostility, extra=''):
    out, start = [], fs
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, '
             'endTime: %d, includeResources: true, %s limit: 10000) { data nextPageTimestamp } } } }'
             % (wc['report'], kind, hostility, wc['fight'], start, fe, extra))
        e = w.query(q)['reportData']['report']['events']
        out += e['data']
        start = e.get('nextPageTimestamp')
    return out


q = ('{ reportData { report(code: "%s") { playerDetails(fightIDs: [%d]) masterData { abilities { gameID name } } } } }'
     % (wc['report'], wc['fight']))
r = w.query(q)['reportData']['report']
names = {a['gameID']: a['name'] for a in r['masterData']['abilities']}
pd = r['playerDetails']['data']['playerDetails']
role, who = {}, {}
for rl in ('tanks', 'healers', 'dps'):
    for p in pd.get(rl, []):
        role[p['id']] = rl[:-1] if rl != 'dps' else 'dps'
        who[p['id']] = f"{p.get('specs', [{}])[0].get('spec', '?') if p.get('specs') else '?'} {p['type']}"
pl = sorted((e for e in events('Casts', 'Friendlies') if e.get('x') is not None and e.get('sourceID') in role),
            key=lambda e: e['timestamp'])
rem = sorted(e['timestamp'] for e in events('Buffs', 'Enemies', 'abilityID: 461895,') if e['type'] == 'removebuff')
begins = sorted(e['timestamp'] for e in events('Casts', 'Enemies', 'abilityID: 461904,') if e['type'] == 'begincast')
waves = []
for t in begins:
    if not waves or t - waves[-1][0] > 15000:
        waves.append([t])
    else:
        waves[-1].append(t)


def positions(t):
    pos = {}
    for e in pl:
        if e['timestamp'] > t:
            break
        if t - e['timestamp'] < 4000:
            pos[e['sourceID']] = (e['x'] / 100, e['y'] / 100)
    return pos


tank_d, cen_d = [], []
for wv in waves:
    r_wave = [t for t in rem if wv[0] <= t <= wv[0] + 15000]
    if not r_wave:
        continue
    t = min(r_wave)
    pos = positions(t)
    stops = [e for e in pl if t - 1000 <= e['timestamp'] <= t]
    print(f"wave at {(wv[0] - fs) / 1000:6.1f} s, first removal +{(t - wv[0]) / 1000:.1f} s ({sum(1 for x in r_wave if x - t < 300)} at once)")
    if not pos:
        continue
    cx = sum(p[0] for p in pos.values()) / len(pos)
    cy = sum(p[1] for p in pos.values()) / len(pos)
    tank = next((k for k in pos if role[k] == 'tank'), None)
    print("  players: " + ", ".join(f"{who[k]} {math.dist(v, (cx, cy)):.1f} from centroid" for k, v in pos.items()))
    for e in stops[-4:]:
        sp = (e['x'] / 100, e['y'] / 100)
        td = math.dist(sp, pos[tank]) if tank else float('nan')
        print(f"  cast {names.get(e['abilityGameID'], e['abilityGameID'])} {e['abilityGameID']} by {who[e['sourceID']]} "
              f"-{(t - e['timestamp']) / 1000:.1f} s: {td:.1f} yd from the tank, {math.dist(sp, (cx, cy)):.1f} from the centroid")
fin = [e for e in events('Casts', 'Enemies', 'abilityID: 461904,') if e['type'] == 'cast' and e.get('x') is not None]
for e in fin:
    op = (e['x'] / 100, e['y'] / 100)
    pos = positions(e['timestamp'])
    print(f"finished orb at {(e['timestamp'] - fs) / 1000:.1f} s: " + ", ".join(f"{who[k]} ({role[k]}) {math.dist(op, v):.1f}" for k, v in pos.items()))
