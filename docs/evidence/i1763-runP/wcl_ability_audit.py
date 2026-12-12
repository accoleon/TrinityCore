#!/usr/bin/env python3
"""Per-ability retail numbers from a `wcl-ref events --json` dump: per player (Class-Spec#id targets only),
the damage events split by unmitigated amount (the direct hit and the periodic tick differ), the interval
between a player's events of one kind, events per player and damage per player."""
import collections, json, statistics, sys

d = json.load(open(sys.argv[1]))
ev = d['kills'][0]['events']
only = set(int(a) for a in sys.argv[2].split(',')) if len(sys.argv) > 2 else None
by_ab = collections.defaultdict(list)
for e in ev:
    if '#' in e['target'] and (only is None or e['ability'] in only):
        by_ab[e['ability']].append(e)
players = sorted({e['target'] for e in ev if '#' in e['target']})
print(f"kill {d['kills'][0]['report']}#{d['kills'][0]['fight']} {d['kills'][0]['duration_s']:.1f} s, {len(players)} players")
for ab, es in sorted(by_ab.items()):
    name = es[0]['ability_name']
    dmg = [e for e in es if e['type'] == 'damage']
    types = collections.Counter(e['type'] for e in es)
    print(f"\n== {ab} {name}: {dict(types)}")
    if not dmg:
        continue
    # cluster the unmitigated amount: groups within 25% of each other
    um = sorted({e.get('unmitigatedAmount', 0) for e in dmg})
    clusters = []
    for u in um:
        if clusters and u <= clusters[-1][-1] * 1.25:
            clusters[-1].append(u)
        else:
            clusters.append([u])
    for c in clusters:
        lo, hi = c[0], c[-1]
        sub = [e for e in dmg if lo <= e.get('unmitigatedAmount', 0) <= hi]
        per_p = collections.Counter(e['target'] for e in sub)
        gaps = []
        last = {}
        for e in sub:
            p = e['target']
            if p in last:
                gaps.append(round(e['t_s'] - last[p], 2))
            last[p] = e['t_s']
        short = [g for g in gaps if g < 4]
        amt = [e['amount'] + e.get('absorbed', 0) for e in sub]
        print(f"  unmitigated {lo}-{hi}: {len(sub)} events, {len(per_p)} players, per player median {statistics.median(per_p.values()) if per_p else 0}"
              f" (min {min(per_p.values())}, max {max(per_p.values())}); taken+absorbed per event median {int(statistics.median(amt))}"
              f"; interval <4 s median {statistics.median(short) if short else '-'} (n {len(short)})"
              f"; t {sub[0]['t_s']:.1f}-{sub[-1]['t_s']:.1f}")
    tot = collections.Counter()
    for e in dmg:
        tot[e['target']] += e['amount'] + e.get('absorbed', 0)
    v = sorted(tot.values())
    print(f"  total per player (taken+absorbed): median {int(statistics.median(v))}, min {v[0]}, max {v[-1]}, players hit {len(v)}")
