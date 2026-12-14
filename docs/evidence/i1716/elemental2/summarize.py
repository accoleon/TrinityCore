#!/usr/bin/env python3
"""Each Elemental bot against its reference player per kill, from the telemetry --players --json files of this set."""
import json, glob, os, sys

here = os.path.dirname(os.path.abspath(__file__))
print(f"{'file':28} {'bot':11} {'ref':20} {'active':>13} {'k/s':>13} {'ratio':>5}  {'LvB':>3} {'LvB/hit':>7} {'LB':>3} {'EB':>3}")
for f in sorted(glob.glob(os.path.join(here, '*-ref-players.json'))):
    d = json.load(open(f))
    for p in d['ref']['pairs']['pairs']:
        if p.get('spec') != 'Shaman-Elemental':
            continue
        ab = {a['ability']: a for a in p['abilities'] if a['kind'] == 'damage'}
        lvb, lb, eb = ab.get('Lava Burst', {}), ab.get('Lightning Bolt', {}), ab.get('Elemental Blast', {})
        r = p['dps'] / p['ref_dps']
        print(f"{os.path.basename(f)[:-len('-ref-players.json')]:28} {p['bot']:11} {p['label']:20} "
              f"{p['active_s']:6.1f}/{p['ref_active_s']:5.1f} {p['dps']:6.1f}/{p['ref_dps']:5.1f} {r:5.2f}{'' if 0.80 <= r <= 1.25 else '*'} "
              f"{lvb.get('casts', 0):3} {(lvb.get('per_cast') or 0) / 1000:6.0f}k {lb.get('casts', 0):3} {eb.get('casts', 0):3}")
