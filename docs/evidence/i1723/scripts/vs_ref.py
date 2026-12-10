#!/usr/bin/env python3
"""One Nek'zali pull (`telemetry <slice> encounter N --json`) against the stored retail reference kill
(docs/reference/venomous-abyss-wcl/3470-nekzali.txt): damage taken by ability (amount plus absorbed, k/s), raid
damage done per second, and each spec's damage per second against the reference player of the same spec.
Usage: vs_ref.py PULL.json REFERENCE.txt"""
import json, re, sys, statistics
pull, ref = json.load(open(sys.argv[1])), open(sys.argv[2]).read()
enc = pull['encounter']
dur = enc.get('duration_s') or (enc['ended_ms'] - enc['opened_ms']) / 1000
rtaken = {int(m[1]): (m[2].strip(), float(m[3])) for m in re.finditer(r'^\s+(\d+) (.+?)\s+([\d.]+) k/s\s+in 1/1', ref, re.M)}
rdps = {}
for m in re.finditer(r'^\s{4}(\w+-[\w]+)\s+([\d.]+) k/s$', ref, re.M):
    rdps.setdefault(m[1], []).append(float(m[2]))
ours = {}
for a in pull['abilities']:
    k = a['spell'] if a['spell'] else 1
    ours.setdefault(k, [a['ability'], 0.0])[1] += (a['amount'] + (a['absorbed'] or 0)) / dur / 1e3
print(f"pull {enc.get('id')} ({dur:.1f} s, band 192.0-240.0 s: {'in' if 192.0 <= dur <= 240.0 else 'OUT'}): damage taken k/s, amount plus absorbed")
print(f"  {'spell':>8}  {'ability':<26}{'ours':>8}{'ref':>8}{'ratio':>7}")
keys = sorted(set(ours) | set(rtaken), key=lambda k: -max(ours.get(k, ['', 0])[1], rtaken.get(k, ('', 0))[1]))
for k in keys:
    o = ours.get(k, [rtaken.get(k, ('?',))[0], 0.0]); r = rtaken.get(k, (o[0], 0.0))[1]
    if max(o[1], r) < 0.5: continue
    print(f"  {k:>8}  {o[0][:25]:<26}{o[1]:8.1f}{r:8.1f}{(o[1]/r if r else float('nan')):7.2f}")
print(f"  {'':>8}  {'total':<26}{sum(v[1] for v in ours.values()):8.1f}{sum(v[1] for v in rtaken.values()):8.1f}")
dd = sum(t['damage_players'] for t in pull['targets']) / dur / 1e6
print(f"raid damage done {dd:.2f} M/s against 1.72 M/s ({dd/1.72:.2f})")
print("spec damage per second against the reference player(s) of the spec (k/s):")
for p in sorted(pull['damage'], key=lambda p: -p['amount']):
    spec = p['spec']
    r = rdps.get(spec)
    ours_k = p['amount'] / dur / 1e3
    print(f"  {p['player']:<12} {spec:<26}{ours_k:8.1f}  ref {('%.1f' % statistics.median(r)) if r else '-':>6}  {('%.2f' % (ours_k/statistics.median(r))) if r else ''}")
