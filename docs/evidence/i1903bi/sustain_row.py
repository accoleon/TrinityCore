#!/usr/bin/env python3
"""One README sustain row per stand_table.py output: tank healing received by source (k/s), absorbs, Restoration on the
tank, purifies, seconds alive after the stand, landed hits from behind. Usage: sustain_row.py FILE..."""
import re, sys
for path in sys.argv[1:]:
    t = open(path).read()
    hdr = t.splitlines()[0]
    m = re.search(r'window ([\d.]+)-([\d.]+)', hdr); span = float(m.group(2)) - float(m.group(1))
    heal = {}
    for l in t.split('-- healing received (k/s)')[1].split('-- absorbed')[0].strip().splitlines():
        p = l.split()
        if len(p) == 3: heal[(p[0], int(p[1]))] = float(p[2])
    ab = dict((int(a), float(b)) for a, b in re.findall(r'(\d+) (\d+)', t.split('-- absorbed by aura (k/s):')[1].splitlines()[0]))
    g = lambda sp: sum(v for (r, s), v in heal.items() if s == sp and r == 'Brew')
    resto = sum(v for (r, s), v in heal.items() if r == 'Resto')
    pur = len(re.findall(r'stagger_cleared \{"spell":119582', t))
    col = re.search(r'collapse ([\d.]+) s, tank death ([\d.]+)', hdr)
    alive = f"{float(col.group(2)) - float(col.group(1)):.1f} s" if col else "-"
    lm = re.search(r'landed melee hits (\d+), at a dodge chance of 100% or more \(from behind\) (\d+); tank step-backs (\d+)', t)
    total = sum(heal.values()) + ab.get(455179, 0) + ab.get(1241059, 0)
    print(f"| {path} | {g(1263408):.0f} | {g(383701):.0f} | {g(216521):.0f} | {ab.get(455179,0):.0f} | {g(143924):.0f} | {ab.get(1241059,0):.0f} | "
          f"{g(124507)+g(178173):.0f} | {g(1265145):.0f} | {g(1295247):.0f} | {resto:.0f} | {total:.0f} | {pur} in {span:.0f} s | {alive} | "
          f"{lm.group(2)} of {lm.group(1)}, steps {lm.group(3)} |")
