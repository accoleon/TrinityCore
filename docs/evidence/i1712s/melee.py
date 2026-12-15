#!/usr/bin/env python3
"""Per melee player of each Twin Fangs / Nek'zali pull: active share, melee-range out_of_range refusal rows per minute,
white swings per minute on the boss, and the melee_gate rows (stand = no spot found, spot = a spot picked).

Usage: melee.py BOTS_EVENTS_SQLITE [ENCOUNTER_ID ...]   (no id: every encounter)
The out_of_range rows are rate-limited per spell (one row per 5 s per spell), so the rate is a lower bound of refusals.
Only rows whose max_range is under 36 yd count (melee-range spells on the twins reach 30.8 yd, 33.5 moving).
"""
import json
import sqlite3
import statistics
import sys
from collections import defaultdict

MELEE = {70: 'Retribution', 71: 'Arms', 72: 'Fury', 73: 'Prot Warrior', 103: 'Feral', 104: 'Guardian', 263: 'Enhancement',
         250: 'Blood', 251: 'Frost DK', 252: 'Unholy', 66: 'Prot Paladin', 268: 'Brewmaster', 269: 'Windwalker',
         577: 'Havoc', 581: 'Vengeance', 255: 'Survival', 259: 'Assassination', 260: 'Outlaw', 261: 'Subtlety'}

db = sqlite3.connect(f'file:{sys.argv[1]}?immutable=1', uri=True)
ids = [int(a) for a in sys.argv[2:]] or [r[0] for r in db.execute('select id from encounter order by id')]
pooled = defaultdict(lambda: defaultdict(list))
for enc in ids:
    name, t0, t1 = db.execute('select name, opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
    dur = (t1 - t0) / 1000.0
    print(f'enc {enc:3d} {name} {dur:.1f}s')
    for guid, pname, spec, present, active, deaths in db.execute(
            'select guid, name, spec, present_ms, active_ms, deaths from encounter_player where encounter=? and is_bot=1', (enc,)):
        if spec not in MELEE:
            continue
        mins = max(present, 1) / 60000.0
        oor, dists, white, stand, spot = 0, [], 0, 0, 0
        for feat, typ, payload in db.execute(
                'select feature, type, payload from event where guid=? and t between ? and ? and ('
                "(feature='rotation' and type='cast' and payload like '%out_of_range%') or (feature='damage' and type='white')"
                " or (feature='pull' and type='melee_gate'))", (guid, t0, t1)):
            p = json.loads(payload)
            if feat == 'rotation':
                if p.get('gate') == 'out_of_range' and p.get('max_range', 99) < 36:
                    oor += 1
                    dists.append(p['distance'])
            elif feat == 'damage':
                if p.get('spell') == 0 and p.get('hand') == 'main' and p.get('target_entry') in (257361, 257368, 0) or \
                        (p.get('spell') == 0 and p.get('hand') == 'main' and name != 'The Twin Fangs'):
                    white += 1
            else:
                if p.get('what') == 'stand':
                    stand += 1
                elif p.get('what') == 'spot':
                    spot += 1
        row = dict(active=100.0 * active / max(present, 1), oor=oor / mins, white=white / mins)
        for k, v in row.items():
            pooled[MELEE[spec]][k].append(v)
        md = f'{statistics.median(dists):5.1f}' if dists else '    -'
        print(f'  {pname:14s} {MELEE[spec]:13s} active {row["active"]:5.1f}%  out_of_range {row["oor"]:5.2f}/min (median dist {md})'
              f'  white {row["white"]:5.1f}/min  melee_gate stand {stand} spot {spot}  deaths {deaths}')
print('\npooled per spec (median of players; worst = lowest active, highest out_of_range)')
for spec, d in sorted(pooled.items()):
    print(f'  {spec:13s} n={len(d["active"]):2d} active med {statistics.median(d["active"]):5.1f}% worst {min(d["active"]):5.1f}%'
          f'  out_of_range med {statistics.median(d["oor"]):5.2f}/min worst {max(d["oor"]):5.2f}/min'
          f'  white med {statistics.median(d["white"]):5.1f}/min')
