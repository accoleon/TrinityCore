#!/usr/bin/env python3
"""Per-hit damage (amount + absorbed) of The Hoardmonger's abilities in `wcl-ref events 3207 --kills N --keystone 24 --limit 0`
output: a bellow's hit (the damage at its cast) apart from its 1 s bleed ticks; median, p25, p75 and max per ability.

usage: ref_hits.py EVENTS_TXT
"""
import re
import statistics
import sys
from collections import defaultdict

row = re.compile(r"^\s+(\d+\.\d)\s+(\S+)\s+(The Hoardmonger)\s+(\S+)\s+(\d+)(?: \+(\d+)abs)?\s+(\d+) (.*)$")
hits = defaultdict(list)
cast_t = {}
kill = None
for line in open(sys.argv[1]):
    if line.startswith("== "):
        kill = line.split()[1]
        cast_t = {}
        continue
    m = re.match(r"^\s+(\d+\.\d)\s+cast\s+The Hoardmonger\s+\S+\s+(\d+) ", line)
    if m:
        cast_t[int(m.group(2))] = float(m.group(1))
        continue
    m = row.match(line)
    if not m or m.group(2) != "damage":
        continue
    t, spell = float(m.group(1)), int(m.group(7))
    amount = int(m.group(5)) + int(m.group(6) or 0)
    kind = ""
    if spell in (1234681, 1235125):
        kind = " hit" if spell in cast_t and abs(t - cast_t[spell]) < 0.3 else " tick"
    hits[(spell, m.group(8).strip() + kind)].append(amount)

for (spell, name), v in sorted(hits.items()):
    v.sort()
    q = statistics.quantiles(v, n=4) if len(v) > 3 else [v[0], v[len(v) // 2], v[-1]]
    print(f"{spell:8d} {name:28s} n {len(v):4d} median {statistics.median(v):9.0f} p25 {q[0]:9.0f} p75 {q[2]:9.0f} max {v[-1]}")
