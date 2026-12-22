#!/usr/bin/env python3
"""tomb.py EVENTS.sqlite START_MS SECONDS [copy letters]: per staged bot, the Glacial Tomb 1241464 ticks it took, its root breaking casts
(Cloak of Shadows 31224, Spirit Walk 58875) and the Pulverize 1240280 hits, in seconds from the start."""
import json, re, sqlite3, sys
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); a = int(sys.argv[2]); b = a + int(sys.argv[3]) * 1000
letters = sys.argv[4] if len(sys.argv) > 4 else 'b'
names = {g: n for g, n in c.execute("select guid,name from bot") if re.match(rf'(Tethou|Gouglor)[acfj][{letters}]$', n)}
W = {1241464: 'tomb tick', 1240280: 'PULVERIZE HIT', 31224: 'Cloak of Shadows', 58875: 'Spirit Walk'}; R = {}
for t, g, f, ty, p in c.execute("select t,guid,feature,type,payload from event where t between ? and ? and feature in ('damage','rotation','encounter') order by t", (a, b)):
    d = json.loads(p)
    if g not in names or d.get('spell') not in W or (f == 'damage' and ty != 'taken') or (f == 'rotation' and ty not in ('cast_verified', 'cast_unverified')): continue
    R.setdefault(names[g], []).append(f"{(t - a) / 1000:.1f} {W[d['spell']]}" + (f" ({d.get('why')})" if f == 'encounter' else ''))
for n in sorted(R): print(n, '|', ', '.join(R[n]))
