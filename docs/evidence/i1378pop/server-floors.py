#!/usr/bin/env python3
"""The server's own surfaces at every spawn (`.bots floors`), cached: server-floors.py <rows.json> <floors.json> [slice]"""
import json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
R, F, S = sys.argv[1], sys.argv[2], (sys.argv[3:] or ['i1378pop'])[0]
c = json.load(open(F)) if os.path.exists(F) else {}
todo = [k for k in dict.fromkeys("%.2f %.2f" % (r[2], r[3]) for r in json.load(open(R))) if k not in c]
def one(k):
    o = subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe', S, 'console', '.bots floors 0 ' + k], capture_output=True, text=True).stdout
    g = re.search(r'grid height ([-\d.]+)', o)
    return k, (dict(grid=float(g[1]), floors=[(float(a), int(b)) for a, b in re.findall(r'^\s*z ([-\d.]+) .*?headroom (\d)', o, re.M)]) if g else None)
with ThreadPoolExecutor(3) as p:
    for n, (k, v) in enumerate(p.map(one, todo)):
        if v: c[k] = v
        if n % 20 == 0: json.dump(c, open(F, 'w'))
json.dump(c, open(F, 'w')); print(len(todo), 'asked', len(c), 'kept')
