#!/usr/bin/env python3
"""Item 1234: pairwise 2D distances of different members' arrived follow stops taken in a use link's mouth (from mouth /
use_link) within 60 s, per instance. Usage: mouth-spacing.py <bots-events.sqlite> <since-ms>"""
import collections, json, math, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
g = collections.defaultdict(list)
for t, gu, p in c.execute("SELECT t, guid, payload FROM event WHERE t>=? AND feature='follow' AND type='stop'", (int(sys.argv[2]),)):
    p = json.loads(p)
    if p.get('phase') == 'arrived' and p.get('from') in ('mouth', 'use_link'):
        g[p.get('instance_id')].append((t, gu, p['stop_x'], p['stop_y']))
allp = []
for k, v in sorted(g.items()):
    ds = [math.hypot(a[2] - b[2], a[3] - b[3]) for i, a in enumerate(v) for b in v[i + 1:] if a[1] != b[1] and abs(a[0] - b[0]) <= 60000]
    allp += ds
    print(f"inst {k}: {len(v)} stops, min pair {min(ds):.2f}" if ds else f"inst {k}: {len(v)} stops")
if allp:
    s = sorted(allp)
    print(f"pairs {len(s)} min {s[0]:.2f} under 0.1 {sum(d < 0.1 for d in s)} under 0.3 {sum(d < 0.3 for d in s)} median {s[len(s)//2]:.2f}")
