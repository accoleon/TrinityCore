#!/usr/bin/env python3
"""Item 1170: per healer, per pull window of a Server.log: DEBUGTEMP1170 cast / energize counts and ordering.

usage: analyze.py <Server.log> <from line> <to line> <label>
"""
import collections, re, sys
path, a, b, label = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
lines = open(path, errors="replace").read().splitlines()[a:b]
C = collections.defaultdict(collections.Counter)
pending = collections.Counter()
for l in lines:
    if m := re.search(r"DEBUGTEMP1170 cast: (\S+) spell (\d+) triggered (\d) holy_power (\d+)", l):
        if m[3] == "0":
            C[m[1]]["cast_" + m[2]] += 1
            C[m[1]]["casts"] += 1
            pending[m[1]] += 1
    elif m := re.search(r"DEBUGTEMP1170 energize: (\S+) spell 88852 amount (-?\d+) power 9 holy_power (\d+)", l):
        C[m[1]]["energize_88852"] += 1
        C[m[1]]["amount_1"] += m[2] == "1"
        if pending[m[1]] <= 0:
            C[m[1]]["energize_without_cast"] += 1
        else:
            pending[m[1]] -= 1
print(f"=== {label}")
for h in sorted(C):
    print(h, dict(sorted(C[h].items())))
