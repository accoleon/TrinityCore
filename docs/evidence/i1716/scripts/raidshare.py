#!/usr/bin/env python3
"""The raid's damage against the summed spec medians of an encounter report (--json): sum of dps over sum of ref_dps, and the
listed specs' vs_ref. Usage: raidshare.py PULL.json..."""
import json, sys
SPECS = ('Hunter-Survival', 'DeathKnight-Unholy', 'Hunter-BeastMastery', 'Hunter-Marksmanship', 'Warrior-Arms', 'Druid-Balance',
         'Monk-Windwalker', 'Warrior-Fury', 'Paladin-Retribution')
for p in sys.argv[1:]:
    d = json.load(open(p))
    rows = d['damage']
    dps = sum(r['dps'] for r in rows); ref = sum(r['ref_dps'] or 0 for r in rows)
    e = d['encounter']
    print(f"{p.split('/')[-1]}: kill {e.get('duration_s', e.get('duration'))} s, raid {dps / 1e6:.2f} M / summed medians {ref / 1e6:.2f} M = {dps / ref:.2f}")
    print('  ' + ', '.join(f"{r['player']} {r['spec'].split('-')[1]} {r['vs_ref']:.2f}" for r in rows if r['spec'] in SPECS))
