#!/usr/bin/env python3
"""Per source and ability, from `wcl-ref events 3421 --type damage --limit 0 --json` output: k/s, hits/min, mean and median.

Usage: retail_abilities.py EVENTS.json [SOURCE_SUBSTRING ...]
"""
import collections
import json
import sys

d = json.load(open(sys.argv[1]))
want = sys.argv[2:]
k = d['kills'][0]
dur = k['duration_s']
agg = collections.defaultdict(list)
for e in k['events']:
    agg[(e['source'].split('#')[0], e['ability'], e['ability_name'])].append(e.get('amount', 0))
print(f"{k['report']}#{k['fight']} {dur:.1f} s; per source, ability: k/s, hits/min, mean k, median k")
for key, a in sorted(agg.items(), key=lambda x: -sum(x[1])):
    if want and not any(w in key[0] for w in want):
        continue
    s = sorted(a)
    print(f"{key[0]:<45} {key[1]:>8} {key[2]:<22} {sum(a)/dur/1000:6.1f} {len(a)*60/dur:6.1f} {sum(a)/len(a)/1000:7.1f} {s[len(s)//2]/1000:7.1f}")
