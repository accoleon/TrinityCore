#!/usr/bin/env python3
"""Per pull (`telemetry <slice> encounter N --json`): kill time against the band (the reference kill to 25% slower),
deaths with their killing spells, raid damage per second, and each player's damage per second against the mean of the
same spec in the stored reference kill (docs/reference/venomous-abyss-wcl/3492-ulatek.txt).
Usage: spec_vs_reference.py REFERENCE.txt PULL.json [...]"""
import json, re, statistics, sys
lines = open(sys.argv[1]).read().splitlines()
head = re.search(r'kill ([\d.]+) s', lines[0])
ref_kill = float(head.group(1))
ref_dps = re.search(r'raid damage done ([\d.]+) M/s', '\n'.join(lines))
spec = {}
inside = False
for line in lines:
    if line.strip().startswith('damage done per player'):
        inside = True
        continue
    if inside:
        m = re.match(r'\s+([A-Za-z]+-[A-Za-z]+)\s+([\d.]+) k/s', line)
        if not m:
            if line.strip() and not line.startswith('    '):
                break
            continue
        spec.setdefault(m.group(1), []).append(float(m.group(2)) * 1000)
ref = {k: statistics.mean(v) for k, v in spec.items()}
lo, hi = ref_kill, ref_kill * 1.25
print(f"reference kill {ref_kill:.1f} s, band {lo:.1f}-{hi:.1f} s, reference raid damage done {ref_dps.group(1)} M/s")
for path in sys.argv[2:]:
    d = json.load(open(path))
    e = d['encounter']
    dur = e['duration_s']
    rows = d['damage']
    total = sum(r['amount'] for r in rows)
    band = 'in band' if lo <= dur <= hi else ('faster than the reference' if dur < lo else 'slower than the band')
    deaths = [(x.get('player'), x.get('ability') or x.get('spell_name') or x.get('killing_blow')) for x in d.get('deaths', [])]
    print(f"pull {e['id']} ({e['result']}, {dur:.1f} s, {band}): raid dps {total / dur / 1e6:.2f} M, deaths {len(deaths)} {deaths}")
    ratios = []
    for r in sorted(rows, key=lambda r: -r['dps']):
        rd = ref.get(r['spec'])
        if rd and r['role'] == 'dps':
            ratios.append(r['dps'] / rd)
        print(f"  {r['player']:<11} {r['spec']:<22} {r['role']:<6} dps {r['dps']:>8.0f} active {r['active']:5.1f}% "
              f"vs_reference {r['dps'] / rd if rd else float('nan'):5.2f}")
    if ratios:
        print(f"  damage specs with a reference: {len(ratios)}, median ratio {statistics.median(ratios):.2f}")
