#!/usr/bin/env python3
"""Retail Enhancement player (actor 5 of YrXcwT3CxzbGtPQg#1): per spell, the non-crit damage per hit before the crit
multiplier (Warcraft Logs unmitigatedAmount) divided by the player's attack power at its latest cast event (the cast
events carry the source's attackPower; includeResources). Inputs: the DamageDone and Casts event dumps of that player."""
import json, statistics as st, sys, bisect
dmg, casts = json.load(open(sys.argv[1])), json.load(open(sys.argv[2]))
cs = sorted((x['timestamp'], x['attackPower']) for x in casts if x.get('resourceActor') == 1 and x.get('attackPower'))
ts = [t for t, _ in cs]
rows = {}
for x in dmg:
    if x['type'] != 'damage' or not x.get('unmitigatedAmount'):
        continue
    i = bisect.bisect_right(ts, x['timestamp']) - 1
    if i < 0:
        continue
    ap = cs[i][1]
    rows.setdefault(x['abilityGameID'], []).append((x['unmitigatedAmount'], ap, x.get('hitType') == 2))
print(f"{'spell':>8} {'hits':>5} {'crit%':>6} {'AP med':>7} {'pre-crit med':>12} {'per AP med':>10}")
for s, r in sorted(rows.items(), key=lambda kv: -sum(a for a, _, _ in kv[1])):
    if len(r) < 5:
        continue
    print(f"{s:>8} {len(r):>5} {100*sum(c for *_, c in r)/len(r):6.1f} {st.median(ap for _, ap, _ in r):7.0f} {st.median(a for a, _, _ in r):12.0f} {st.median(a/ap for a, ap, _ in r):10.2f}")
