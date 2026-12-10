#!/usr/bin/env python3
"""The raid's damage taken per second by ability in one pull (`telemetry <slice> encounter N --json`, all abilities from
the spell rows) beside the Warcraft Logs raid finder median of the same ability (coiledaltar.out).
Usage: taken_vs_retail.py PULL.json coiledaltar.out"""
import json, re, sys
d = json.load(open(sys.argv[1]))
dur = d['encounter']['duration_s']
ref = {}
for line in open(sys.argv[2]):
    m = re.match(r'\s+(\d+) (.+?)\s+([\d.]+) k/s\s+in (\d+)/(\d+)', line)
    if m:
        ref[int(m.group(1))] = (m.group(2).strip(), float(m.group(3)))
ours = {}
for a in d['abilities']:
    # a spell id can have several attackers (one row each); melee is spell 0 here and 1 in Warcraft Logs
    k = a['spell'] or 1
    ours[k] = (a['ability'], ours.get(k, ('', 0))[1] + (a['amount'] + (a['absorbed'] or 0)) / dur / 1000)
print(f"pull {d['encounter']['id']} ({dur:.1f} s): raid damage taken per second by ability, amount plus absorbed, against the retail raid finder median")
print(f"{'spell':>8}  {'ability':<26} {'ours k/s':>9} {'retail k/s':>10}")
ids = sorted(set(ours) | {k for k, v in ref.items() if v[1] >= 1.0}, key=lambda k: -max(ours.get(k, ('', 0))[1], ref.get(k, ('', 0))[1]))
for k in ids:
    name = ours.get(k, ref.get(k, ('?', 0)))[0]
    print(f"{k:>8}  {name:<26} {ours.get(k, ('', 0))[1]:9.1f} {ref.get(k, ('', 0))[1]:10.1f}")
print(f"{'':>8}  {'total':<26} {sum(v[1] for v in ours.values()):9.1f} {sum(v[1] for v in ref.values()):10.1f}")
