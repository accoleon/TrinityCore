#!/usr/bin/env python3
"""Where the retail party stands against a caster's cast in Den of Nalorakk, from the run start to the end of The Hoardmonger's
pull: per begun Healing Breeze 1297696 / Earth Bolt 1241214 the caster's position (the begincast's resources), every player's
last position (their casts, within 3 s), the distance to the nearest member, to the tank and to the nearest melee member, how
far the caster moved since its first cast of the pull, and the outcome (interrupted by whom from how far, went off, cut).
Usage: ref_caster_reach.py RUN_ID [RUN_ID...]"""
import json
import math
import os
import statistics
import sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl  # noqa: E402
REF = Path('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk')
w = wcl.Wcl(Path(os.environ.get('RUNTIME_ROOT', '/home/accoleon/wowmidnight-runtime')) / 'cache' / 'warcraftlogs')
SPELLS = {1297696: 'Healing Breeze', 1241214: 'Earth Bolt'}
MELEE = {'Brewmaster', 'Guardian', 'Blood', 'Vengeance', 'Protection', 'Feral', 'Arms', 'Fury', 'Outlaw', 'Assassination',
         'Subtlety', 'Windwalker', 'Survival', 'Enhancement', 'Retribution', 'Unholy', 'Frost', 'Havoc'}


def ev(code, fight, start, end, dt, host, extra=''):
    out = []
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, '
             'endTime: %d, includeResources: true, %s limit: 10000) { data nextPageTimestamp } } } }'
             % (code, dt, host, fight, start, end, extra))
        e = w.query(q)['reportData']['report']['events']
        out += e['data']
        start = e.get('nextPageTimestamp')
    return out


rows = defaultdict(list)
for rid in sys.argv[1:]:
    d = json.loads((REF / f'{rid}.json').read_text())
    wc = d['wcl']
    code, fight, fs = wc['report'], wc['fight'], wc['fight_start_ms'] - wc['report_start_ms']
    hoard = next(p for p in d['pulls'] if p['boss'] == 'The Hoardmonger')
    end = fs + int(hoard['fight_end_s'] * 1000)
    pd = w.query('{ reportData { report(code: "%s") { playerDetails(fightIDs: [%d]) } } }' % (code, fight))
    pd = pd['reportData']['report']['playerDetails']['data']['playerDetails']
    role, spec = {}, {}
    for rl in ('tanks', 'healers', 'dps'):
        for p in pd.get(rl, []):
            role[p['id']] = rl
            spec[p['id']] = (p.get('specs') or [{'spec': '?'}])[0]['spec']
    mine = sorted((e for e in ev(code, fight, fs, end, 'Casts', 'Friendlies') if e.get('x') is not None and e.get('sourceID') in role),
                  key=lambda e: e['timestamp'])
    hit = sorted((e for e in ev(code, fight, fs, end, 'DamageTaken', 'Friendlies') if e.get('x') is not None
                  and e.get('resourceActor') == 2 and e.get('targetID') in role), key=lambda e: e['timestamp'])
    track = sorted([(e['timestamp'], e['sourceID'], e['x'] / 100, e['y'] / 100) for e in mine] +
                   [(e['timestamp'], e['targetID'], e['x'] / 100, e['y'] / 100) for e in hit])
    enemy = ev(code, fight, fs, end, 'Casts', 'Enemies')
    intr = [e for e in ev(code, fight, fs, end, 'Interrupts', 'Friendlies')]
    # an enemy's position: its own casts' resources and the members' damage on it (the target's resources)
    etrack = defaultdict(list)
    for e in enemy:
        if e.get('x') is not None and e.get('resourceActor') == 1:
            etrack[(e['sourceID'], e.get('sourceInstance', 0))].append((e['timestamp'], e['x'] / 100, e['y'] / 100))
    for e in ev(code, fight, fs, end, 'DamageDone', 'Friendlies'):
        if e.get('x') is not None and e.get('resourceActor') == 2:
            etrack[(e['targetID'], e.get('targetInstance', 0))].append((e['timestamp'], e['x'] / 100, e['y'] / 100))
    for v in etrack.values():
        v.sort()
    first_seen = {k: v[0] for k, v in etrack.items()}
    begins = [e for e in enemy if e['type'] == 'begincast' and e['abilityGameID'] in SPELLS]
    for b in begins:
        t, key = b['timestamp'], (b['sourceID'], b.get('sourceInstance', 0))
        near_t = [p for p in etrack.get(key, []) if abs(p[0] - t) < 2500]
        if not near_t:
            continue
        p0 = min(near_t, key=lambda p: abs(p[0] - t))
        cp = (p0[1], p0[2])
        pos = {}
        for tt, who, x, y in track:
            if tt > t:
                break
            if t - tt < 3000:
                pos[who] = (x, y)
        if len(pos) < 3:
            continue
        dist = {k: math.dist(cp, v) for k, v in pos.items()}
        near = min(dist.values())
        tank = min((v for k, v in dist.items() if role[k] == 'tanks'), default=float('nan'))
        melee = min((v for k, v in dist.items() if spec[k] in MELEE and role[k] != 'tanks'), default=float('nan'))
        fs0 = first_seen.get(key)
        moved = math.dist(cp, fs0[1:]) if fs0 else float('nan')
        cut = next((i for i in intr if (i.get('targetID'), i.get('targetInstance', 0)) == key
                    and i.get('extraAbilityGameID') == b['abilityGameID'] and t <= i['timestamp'] <= t + 4000), None)
        went = any(e['type'] == 'cast' and (e['sourceID'], e.get('sourceInstance', 0)) == key and e['abilityGameID'] == b['abilityGameID']
                   and t < e['timestamp'] <= t + 4000 for e in enemy)
        if cut:
            who = cut['sourceID']
            outcome = f"interrupted {spec.get(who, '?')} {dist.get(who, float('nan')):.0f} yd"
        else:
            outcome = 'went off' if went else 'cut'
        rows[b['abilityGameID']].append((near, tank, melee, moved, outcome))
        print(f"{rid} +{d['mythic_level']} {(t - fs) / 1000:7.1f} s {SPELLS[b['abilityGameID']]:<14} near {near:5.1f} tank {tank:5.1f} "
              f"melee {melee:5.1f} moved {moved:5.1f}  {outcome}")
for sid, r in rows.items():
    med = lambda i: statistics.median(x[i] for x in r if not math.isnan(x[i]))  # noqa: E731
    print(f"== {SPELLS[sid]}: {len(r)} begun; median nearest member {med(0):.1f} yd, tank {med(1):.1f}, melee {med(2):.1f}, caster moved {med(3):.1f}; "
          f"nearest > 30 yd {sum(1 for x in r if x[0] > 30)}, > 10 yd {sum(1 for x in r if x[0] > 10)}; "
          f"interrupted {sum(1 for x in r if x[4].startswith('interrupted'))}, went off {sum(1 for x in r if x[4] == 'went off')}")
